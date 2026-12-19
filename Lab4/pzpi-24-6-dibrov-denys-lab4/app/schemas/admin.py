from pydantic import BaseModel, ConfigDict, Field
from app.core.enums import UserRole


class UserRoleUpdate(BaseModel):
    model_config = ConfigDict(extra="forbid")
    role: UserRole


class SettingsUpdate(BaseModel):
    model_config = ConfigDict(extra="forbid")
    max_photo_size_mib: int = Field(ge=1, le=10, strict=True)


class SettingsResponse(SettingsUpdate):
    model_config = ConfigDict(from_attributes=True)


class StatsResponse(BaseModel):
    users: int
    admins: int
    drones: int
    active_service_sessions: int
    completed_service_sessions: int
    active_checklists: int
    completed_checklists: int
    active_telemetry_sessions: int
    completed_telemetry_sessions: int
    photos: int
    measurements: int
