FROM python:3.12-slim

ENV PYTHONDONTWRITEBYTECODE=1 \
    PYTHONUNBUFFERED=1

WORKDIR /app

# Встановлення залежностей
COPY requirements.txt .
RUN python -m pip install --no-cache-dir -r requirements.txt

# Копіювання серверної частини
COPY app/ ./app/
COPY migrations/ ./migrations/
COPY scripts/ ./scripts/
COPY tests/ ./tests/

COPY main.py database.py alembic.ini test_service_session_helpers.py ./

# Створення непривілейованого користувача
RUN useradd --create-home --user-group --uid 10001 dronecare \
    && mkdir -p /app/uploads/service_photos \
    && chown -R dronecare:dronecare /app/uploads

USER dronecare

# Порт серверної частини
EXPOSE 8000

# Запуск FastAPI через Uvicorn
CMD ["uvicorn", "main:app", "--host", "0.0.0.0", "--port", "8000"]