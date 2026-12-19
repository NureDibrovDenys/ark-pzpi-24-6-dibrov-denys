from datetime import datetime, timezone, timedelta

from fastapi import HTTPException
from sqlalchemy import select
from sqlalchemy.exc import SQLAlchemyError
from sqlalchemy.orm import Session

from app.crud.telemetry_session import get_telemetry_session
from app.models.telemetry.telemetry_measurement import TelemetryMeasurement
from app.models.user import User
from app.schemas.telemetry_measurement import TelemetryMeasurementCreate


def create_telemetry_measurement(
    db: Session,
    session_id: int,
    data: TelemetryMeasurementCreate,
    current_user: User,
) -> TelemetryMeasurement:

    telemetry_session = get_telemetry_session(
        db,
        session_id,
        current_user,
        for_update=True,
    )

    measurement_data = data.model_dump(
        exclude={"elapsed_ms"}
    )

    if data.elapsed_ms is not None:
        measurement_data["measured_at"] = (
            telemetry_session.started_at
            + timedelta(milliseconds=data.elapsed_ms)
        )

    # Перевірка повторного вимірювання
    if data.client_measurement_id is not None:
        existing = db.scalar(
            select(TelemetryMeasurement).where(
                TelemetryMeasurement.telemetry_session_id == session_id,
                TelemetryMeasurement.client_measurement_id
                == data.client_measurement_id,
            )
        )

        if existing is not None:
            fields = (
                "acceleration_x",
                "acceleration_y",
                "acceleration_z",
                "temperature_c",
                "voltage_v",
            )

            same_values = all(
                getattr(existing, field) == measurement_data[field]
                for field in fields
            )

            requested_time = measurement_data["measured_at"]

            same_time = (
                requested_time is None
                or existing.measured_at == requested_time
            )

            if not same_values or not same_time:
                raise HTTPException(
                    status_code=409,
                    detail="Ідентифікатор вже належить іншому вимірюванню",
                )

            return existing

    if telemetry_session.ended_at is not None:
        raise HTTPException(
            status_code=409,
            detail="Не можна додати вимірювання до завершеної сесії",
        )

    if measurement_data["measured_at"] is None:
        measurement_data["measured_at"] = datetime.now(timezone.utc)

    if measurement_data["measured_at"] < telemetry_session.started_at:
        raise HTTPException(
            status_code=422,
            detail="Час вимірювання не може бути раніше за початок сесії",
        )

    if measurement_data["measured_at"] > datetime.now(timezone.utc):
        raise HTTPException(
            status_code=422,
            detail="Час вимірювання не може бути в майбутньому",
        )

    measurement = TelemetryMeasurement(
        **measurement_data,
        telemetry_session_id=session_id,
    )

    db.add(measurement)

    try:
        db.commit()
    except SQLAlchemyError:
        db.rollback()
        raise

    db.refresh(measurement)

    return measurement

def get_telemetry_measurements(
    db: Session,
    session_id: int,
    current_user: User,
    offset: int = 0,
    limit: int = 50,
    measured_from: datetime | None = None,
    measured_to: datetime | None = None,
) -> list[TelemetryMeasurement]:
    get_telemetry_session(db, session_id, current_user)

    if (
        measured_from is not None
        and measured_to is not None
        and measured_from > measured_to
    ):
        raise HTTPException(
            status_code=422,
            detail="Початок періоду не може бути пізніше за кінець",
        )

    statement = select(TelemetryMeasurement).where(
        TelemetryMeasurement.telemetry_session_id == session_id
    )

    if measured_from is not None:
        statement = statement.where(
            TelemetryMeasurement.measured_at >= measured_from
        )

    if measured_to is not None:
        statement = statement.where(
            TelemetryMeasurement.measured_at <= measured_to
        )

    statement = (
        statement
        .order_by(
            TelemetryMeasurement.measured_at,
            TelemetryMeasurement.id,
        )
        .offset(offset)
        .limit(limit)
    )

    return list(db.scalars(statement).all())
