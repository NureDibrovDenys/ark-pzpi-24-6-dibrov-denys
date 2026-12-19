from datetime import datetime, timezone

from fastapi import HTTPException

from app.crud.service_session import (
    ensure_service_session_active,
)
from app.models.service_session import ServiceSession


def test_active_service_session():
    service_session = ServiceSession(
        id=1,
        drone_id=1,
        started_at=datetime.now(timezone.utc),
        ended_at=None,
    )

    ensure_service_session_active(service_session)

    print("OK: активний сервісний сеанс пройшов перевірку")


def test_completed_service_session():
    service_session = ServiceSession(
        id=2,
        drone_id=1,
        started_at=datetime.now(timezone.utc),
        ended_at=datetime.now(timezone.utc),
    )

    try:
        ensure_service_session_active(service_session)
    except HTTPException as exc:
        assert exc.status_code == 409
        assert exc.detail == "Сервісний сеанс вже завершено"

        print("OK: завершений сеанс відхилено з кодом 409")
    else:
        raise AssertionError(
            "Завершений сеанс не повинен проходити перевірку"
        )


if __name__ == "__main__":
    test_active_service_session()
    test_completed_service_session()