from datetime import datetime, timezone
from pydantic import AwareDatetime, BaseModel, ConfigDict, Field, field_validator


class ServiceSessionBase(BaseModel):
    started_at: AwareDatetime
    description: str | None = Field(default=None, max_length=255)


class ServiceSessionCreate(ServiceSessionBase):
    model_config = ConfigDict(extra="forbid")
    started_at: AwareDatetime = Field(default_factory=lambda: datetime.now(timezone.utc))

    @field_validator("started_at")
    @classmethod
    def validate_started_at(cls, value: datetime) -> datetime:
        if value > datetime.now(timezone.utc):
            raise ValueError("Дата початку не може бути в майбутньому")
        return value


class ServiceSessionUpdate(ServiceSessionBase):
    model_config = ConfigDict(extra="forbid")
    description: str | None = Field(..., max_length=255)


class ServiceSessionComplete(BaseModel):
    model_config = ConfigDict(extra="forbid")
    ended_at: AwareDatetime | None = None


class ServiceSessionResponse(ServiceSessionBase):
    model_config = ConfigDict(from_attributes=True)
    id: int
    drone_id: int
    ended_at: AwareDatetime | None
