from fastapi import APIRouter, Depends, Query
from sqlalchemy.orm import Session
from app.api.dependencies import require_admin
from app.crud import admin as crud
from app.models.user import User
from app.schemas.admin import UserRoleUpdate, SettingsUpdate, SettingsResponse, StatsResponse
from app.schemas.user import UserResponse
from database import get_db

router = APIRouter(prefix="/admin", tags=["Administration"], dependencies=[Depends(require_admin)])


@router.get("/users", response_model=list[UserResponse])
def users(offset: int = Query(0, ge=0), limit: int = Query(50, ge=1, le=100), db: Session = Depends(get_db)):
    return crud.list_users(db, offset, limit)


@router.get("/users/{user_id}", response_model=UserResponse)
def user(user_id: int, db: Session = Depends(get_db)):
    return crud.get_user(db, user_id)


@router.patch("/users/{user_id}/role", response_model=UserResponse)
def role(user_id: int, data: UserRoleUpdate, db: Session = Depends(get_db), actor: User = Depends(require_admin)):
    return crud.change_role(db, user_id, data.role, actor.id)


@router.get("/stats", response_model=StatsResponse)
def stats(db: Session = Depends(get_db)):
    return crud.get_stats(db)


@router.get("/settings", response_model=SettingsResponse)
def settings(db: Session = Depends(get_db)):
    return crud.get_settings(db)


@router.patch("/settings", response_model=SettingsResponse)
def update_settings(data: SettingsUpdate, db: Session = Depends(get_db)):
    return crud.update_settings(db, data.max_photo_size_mib)
