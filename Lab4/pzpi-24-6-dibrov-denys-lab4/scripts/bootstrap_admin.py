"""Одноразове призначення першого адміністратора локальним оператором."""
import argparse
from sqlalchemy import select, func
from database import SessionLocal
from app.core.enums import UserRole
from app.models import User
from app.crud.admin import lock_role_changes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("email")
    args = parser.parse_args()
    with SessionLocal.begin() as db:
        lock_role_changes(db)
        if db.scalar(select(func.count()).select_from(User).where(User.role == UserRole.ADMIN)):
            raise SystemExit("Адміністратор уже існує; використовуйте API.")
        user = db.scalar(select(User).where(User.email == args.email))
        if user is None:
            raise SystemExit("Користувача не знайдено; спочатку зареєструйте його.")
        user.role = UserRole.ADMIN
    print("Першого адміністратора призначено.")


if __name__ == "__main__":
    main()
