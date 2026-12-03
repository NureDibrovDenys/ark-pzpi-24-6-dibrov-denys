from sqlalchemy import CheckConstraint, Integer
from sqlalchemy.orm import Mapped, mapped_column
from database import Base


class SystemSettings(Base):
    __tablename__ = "system_settings"
    __table_args__ = (
        CheckConstraint("id = 1", name="ck_system_settings_singleton"),
        CheckConstraint("max_photo_size_mib BETWEEN 1 AND 10", name="ck_system_settings_photo_size"),
    )
    id: Mapped[int] = mapped_column(Integer, primary_key=True, autoincrement=False)
    max_photo_size_mib: Mapped[int] = mapped_column(Integer, nullable=False, server_default="10")
