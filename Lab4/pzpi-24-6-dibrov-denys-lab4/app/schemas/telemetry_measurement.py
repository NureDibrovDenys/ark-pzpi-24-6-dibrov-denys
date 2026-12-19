from uuid import UUID

from pydantic import (
    AwareDatetime,
    BaseModel,
    ConfigDict,
    Field,
    model_validator,
)


class TelemetryMeasurementBase(BaseModel):
    model_config = ConfigDict(
        extra="forbid",
        allow_inf_nan=False,
    )

    client_measurement_id: UUID | None = None

    acceleration_x: float
    acceleration_y: float
    acceleration_z: float

    temperature_c: float
    voltage_v: float = Field(ge=0)


class TelemetryMeasurementCreate(TelemetryMeasurementBase):
    measured_at: AwareDatetime | None = None

    elapsed_ms: int | None = Field(
        default=None,
        ge=0,
        le=4294967295,
        strict=True,
    )

    @model_validator(mode="after")
    def validate_measurement_time(self):
        if self.measured_at is not None and self.elapsed_ms is not None:
            raise ValueError(
                "Необхідно вказати лише один спосіб передавання часу"
            )
        return self


class TelemetryMeasurementResponse(TelemetryMeasurementBase):
    model_config = ConfigDict(from_attributes=True)

    id: int
    telemetry_session_id: int
    measured_at: AwareDatetime