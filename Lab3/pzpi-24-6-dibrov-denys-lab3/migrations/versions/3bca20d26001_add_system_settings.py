"""Add configurable system settings.

Revision ID: 3bca20d26001
Revises: ec0870f94c3a
"""
from alembic import op
import sqlalchemy as sa

revision = "3bca20d26001"
down_revision = "ec0870f94c3a"
branch_labels = None
depends_on = None


def upgrade():
    table = op.create_table(
        "system_settings",
        sa.Column("id", sa.Integer(), primary_key=True, autoincrement=False),
        sa.Column("max_photo_size_mib", sa.Integer(), nullable=False, server_default="10"),
        sa.CheckConstraint("id = 1", name="ck_system_settings_singleton"),
        sa.CheckConstraint("max_photo_size_mib BETWEEN 1 AND 10", name="ck_system_settings_photo_size"),
    )
    op.bulk_insert(table, [{"id": 1, "max_photo_size_mib": 10}])


def downgrade():
    op.drop_table("system_settings")
