from fastapi import HTTPException
from sqlalchemy import func, select, text
from sqlalchemy.exc import SQLAlchemyError
from sqlalchemy.orm import Session
from app.core.enums import UserRole, CheckListExecutionStatus
from app.models import (User, Drone, ServiceSession, ChecklistExecution,
                        TelemetrySession, TelemetryMeasurement, ServicePhoto, SystemSettings)
from app.schemas.admin import StatsResponse

# Єдиний ключ для серіалізації змін ролей та початкового призначення адміністратора.
ROLE_LOCK_KEY = 30726001


def lock_role_changes(db: Session) -> None:
    db.execute(text("SELECT pg_advisory_xact_lock(:key)"), {"key": ROLE_LOCK_KEY})


def _commit(db: Session) -> None:
    try:
        db.commit()
    except SQLAlchemyError:
        db.rollback()
        raise


def list_users(db: Session, offset: int, limit: int) -> list[User]:
    return list(db.scalars(select(User).order_by(User.id).offset(offset).limit(limit)).all())


def get_user(db: Session, user_id: int) -> User:
    user = db.get(User, user_id, populate_existing=True)
    if user is None:
        raise HTTPException(status_code=404, detail="Користувача не знайдено")
    return user


def change_role(db: Session, user_id: int, role: UserRole, actor_id: int) -> User:
    lock_role_changes(db)
    # Повторна перевірка прав після очікування блокування.
    actor = get_user(db, actor_id)
    if actor.role != UserRole.ADMIN:
        raise HTTPException(status_code=403, detail="Доступ дозволений лише адміністратору")
    user = get_user(db, user_id)
    if user.role == UserRole.ADMIN and role == UserRole.USER:
        count = db.scalar(select(func.count()).select_from(User).where(User.role == UserRole.ADMIN))
        if count <= 1:
            raise HTTPException(status_code=409, detail="Не можна понизити останнього адміністратора")
    user.role = role
    _commit(db)
    db.refresh(user)
    return user


def get_settings(db: Session) -> SystemSettings:
    settings = db.get(SystemSettings, 1, populate_existing=True)
    if settings is None:
        raise HTTPException(status_code=503, detail="Налаштування не ініціалізовано; виконайте міграції")
    return settings


def get_photo_limit_mib(db: Session) -> int:
    return get_settings(db).max_photo_size_mib


def update_settings(db: Session, max_photo_size_mib: int) -> SystemSettings:
    settings = db.scalar(select(SystemSettings).where(SystemSettings.id == 1).with_for_update().execution_options(populate_existing=True))
    if settings is None:
        raise HTTPException(status_code=503, detail="Налаштування не ініціалізовано")
    settings.max_photo_size_mib = max_photo_size_mib
    _commit(db)
    db.refresh(settings)
    return settings


def get_stats(db: Session) -> StatsResponse:
    # Один SQL-запит забезпечує єдиний знімок лічильників.
    def count(model, *conditions):
        return select(func.count()).select_from(model).where(*conditions).scalar_subquery()
    counters = {
        "users": count(User),
        "admins": count(User, User.role == UserRole.ADMIN),
        "drones": count(Drone),
        "active_service_sessions": count(ServiceSession, ServiceSession.ended_at.is_(None)),
        "completed_service_sessions": count(ServiceSession, ServiceSession.ended_at.is_not(None)),
        "active_checklists": count(ChecklistExecution, ChecklistExecution.status == CheckListExecutionStatus.IN_PROGRESS),
        "completed_checklists": count(ChecklistExecution, ChecklistExecution.status == CheckListExecutionStatus.COMPLETED),
        "active_telemetry_sessions": count(TelemetrySession, TelemetrySession.ended_at.is_(None)),
        "completed_telemetry_sessions": count(TelemetrySession, TelemetrySession.ended_at.is_not(None)),
        "photos": count(ServicePhoto),
        "measurements": count(TelemetryMeasurement),
    }
    row = db.execute(select(*(v.label(k) for k, v in counters.items()))).mappings().one()
    return StatsResponse(**row)
