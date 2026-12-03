from datetime import datetime, timezone

from fastapi import HTTPException
from sqlalchemy import delete, func, or_, select
from sqlalchemy.exc import IntegrityError, SQLAlchemyError
from sqlalchemy.orm import Session

from app.core.enums import CheckListExecutionStatus
from app.crud.drone import get_drone
from app.models.checklists import ChecklistExecution
from app.models.telemetry import TelemetrySession
from app.models.service_session import ServiceSession
from app.models.user import User
from app.schemas.service_session import (
    ServiceSessionCreate,
    ServiceSessionUpdate,
)


def get_service_session(
    db: Session,
    drone_id: int,
    session_id: int,
    current_user: User,
    *,
    for_update: bool = False,
) -> ServiceSession:
    get_drone(db, drone_id, current_user)
    statement = select(ServiceSession).where(
        ServiceSession.id == session_id,
        ServiceSession.drone_id == drone_id,
    )
    # Блокування батьківського рядка до commit/rollback.
    if for_update:
        statement = statement.with_for_update().execution_options(populate_existing=True)
    service_session = db.scalar(statement)

    if service_session is None:
        raise HTTPException(
            status_code=404,
            detail="Сервісний сеанс у цьому дроні не знайдено",
        )

    return service_session


def ensure_service_session_active(service_session: ServiceSession) -> None:
    if service_session.ended_at is not None:
        raise HTTPException(status_code=409, detail="Сервісний сеанс вже завершено")


def get_service_sessions(
    db: Session,
    drone_id: int,
    current_user: User,
    offset: int = 0,
    limit: int = 50,
) -> list[ServiceSession]:
    get_drone(db, drone_id, current_user)

    statement = (
        select(ServiceSession)
        .where(ServiceSession.drone_id == drone_id)
        .order_by(
            ServiceSession.started_at.desc(),
            ServiceSession.id.desc(),
        )
        .offset(offset)
        .limit(limit)
    )

    return list(db.scalars(statement).all())


def _save_service_session(
    db: Session,
    service_session: ServiceSession,
) -> ServiceSession:
    try:
        db.commit()
    except SQLAlchemyError:
        db.rollback()
        raise

    db.refresh(service_session)
    return service_session


def create_service_session(
    db: Session,
    drone_id: int,
    data: ServiceSessionCreate,
    current_user: User,
) -> ServiceSession:
    get_drone(db, drone_id, current_user)

    service_session = ServiceSession(
        drone_id=drone_id,
        started_at=data.started_at,
        description=data.description,
        ended_at=None,
    )

    db.add(service_session)

    return _save_service_session(db, service_session)


def update_service_session(
    db: Session,
    drone_id: int,
    session_id: int,
    data: ServiceSessionUpdate,
    current_user: User,
) -> ServiceSession:
    service_session = get_service_session(
        db, drone_id, session_id, current_user, for_update=True
    )
    # Опис можна змінювати навіть після завершення.
    if data.started_at != service_session.started_at:
        ensure_service_session_active(service_session)
        if data.started_at > datetime.now(timezone.utc):
            raise HTTPException(status_code=422, detail="Дата початку не може бути в майбутньому")
        has_related_processes = db.scalar(
            select(ServiceSession.id).where(
                ServiceSession.id == service_session.id,
                or_(ServiceSession.checklist_executions.any(),
                    ServiceSession.telemetry_sessions.any()),
            )
        ) is not None
        if has_related_processes:
            raise HTTPException(status_code=409, detail=(
                "Не можна змінити час початку сервісного сеансу, який має чеклісти або телеметрію"
            ))
        service_session.started_at = data.started_at
    service_session.description = data.description
    return _save_service_session(db, service_session)


def complete_service_session(
    db: Session, drone_id: int, session_id: int, current_user: User,
    ended_at: datetime | None = None,
) -> ServiceSession:
    service_session = get_service_session(db, drone_id, session_id, current_user, for_update=True)
    ensure_service_session_active(service_session)
    # Незавершені дочірні процеси блокують завершення, але FAILED-відповіді — ні.
    if db.scalar(select(ChecklistExecution.id).where(
        ChecklistExecution.service_session_id == session_id,
        ChecklistExecution.status == CheckListExecutionStatus.IN_PROGRESS,
    ).limit(1)) is not None:
        raise HTTPException(status_code=409, detail="Є незавершені проходження чеклістів")
    if db.scalar(select(TelemetrySession.id).where(
        TelemetrySession.service_session_id == session_id,
        TelemetrySession.ended_at.is_(None),
    ).limit(1)) is not None:
        raise HTTPException(status_code=409, detail="Є незавершені телеметричні сесії")
    now = datetime.now(timezone.utc)
    ended_at = now if ended_at is None else ended_at
    if ended_at.tzinfo is None or ended_at.utcoffset() is None:
        raise HTTPException(status_code=422, detail="Час завершення повинен містити часовий пояс")
    if not service_session.started_at <= ended_at <= now:
        raise HTTPException(status_code=422, detail="Час завершення має бути між початком сеансу та поточним часом")
    last_checklist = db.scalar(select(func.max(ChecklistExecution.completed_at)).where(
        ChecklistExecution.service_session_id == session_id))
    last_telemetry = db.scalar(select(func.max(TelemetrySession.ended_at)).where(
        TelemetrySession.service_session_id == session_id))
    if any(value is not None and ended_at < value for value in (last_checklist, last_telemetry)):
        raise HTTPException(status_code=422, detail="Час завершення раніше завершення пов'язаного процесу")
    service_session.ended_at = ended_at
    # Статус справності дрона не змінюється автоматично.
    return _save_service_session(db, service_session)


def delete_service_session(
    db: Session,
    drone_id: int,
    session_id: int,
    current_user: User,
) -> None:
    service_session = get_service_session(
        db, drone_id, session_id, current_user, for_update=True
    )
    ensure_service_session_active(service_session)

    has_related_records = db.scalar(
        select(ServiceSession.id)
        .where(
            ServiceSession.id == service_session.id,
            or_(
                ServiceSession.checklist_executions.any(),
                ServiceSession.photos.any(),
                ServiceSession.telemetry_sessions.any(),
            ),
        )
        .limit(1)
    ) is not None

    if has_related_records:
        raise HTTPException(
            status_code=409,
            detail=(
                "Не можна видалити сервісний сеанс, "
                "який має чеклісти, фото або телеметрію"
            ),
        )

    try:
        db.execute(
            delete(ServiceSession).where(
                ServiceSession.id == service_session.id
            )
        )
        db.commit()
    except IntegrityError as exc:
        db.rollback()

        if getattr(exc.orig, "sqlstate", None) == "23503":
            raise HTTPException(
                status_code=409,
                detail="Сервісний сеанс має пов’язані записи",
            ) from None

        raise
    except SQLAlchemyError:
        db.rollback()
        raise
