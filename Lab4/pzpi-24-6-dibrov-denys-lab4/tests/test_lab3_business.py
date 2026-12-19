"""Unit tests with mocked DB; run in the project virtual environment."""
import unittest
from unittest.mock import MagicMock, patch
from datetime import datetime, timedelta, timezone
from types import SimpleNamespace
from fastapi import HTTPException
from app.crud import service_session as crud
from app.crud import admin
from app.core.enums import UserRole


class CompletionTests(unittest.TestCase):
    def setUp(self):
        self.now = datetime.now(timezone.utc)
        self.parent = SimpleNamespace(id=1, started_at=self.now-timedelta(hours=2), ended_at=None)
        self.db = MagicMock()
        self.user = MagicMock()

    def run_complete(self, values, ended_at=None):
        self.db.scalar.side_effect = values
        with patch.object(crud, 'get_service_session', return_value=self.parent), patch.object(crud, '_save_service_session', return_value=self.parent):
            return crud.complete_service_session(self.db, 1, 1, self.user, ended_at)

    def test_empty_complete(self):
        result = self.run_complete([None, None, None, None])
        self.assertIsNotNone(result.ended_at)

    def test_active_checklist(self):
        with self.assertRaises(HTTPException) as cm:
            self.run_complete([2])
        self.assertEqual(cm.exception.status_code, 409)
        self.assertIsNone(self.parent.ended_at)

    def test_active_telemetry(self):
        with self.assertRaises(HTTPException) as cm:
            self.run_complete([None, 3])
        self.assertEqual(cm.exception.status_code, 409)

    def test_repeat(self):
        self.parent.ended_at = self.now
        with self.assertRaises(HTTPException) as cm:
            self.run_complete([])
        self.assertEqual(cm.exception.status_code, 409)

    def test_future(self):
        with self.assertRaises(HTTPException) as cm:
            self.run_complete([None, None], self.now+timedelta(days=1))
        self.assertEqual(cm.exception.status_code, 422)

    def test_before_child(self):
        with self.assertRaises(HTTPException) as cm:
            self.run_complete([None, None, self.now, None], self.now-timedelta(hours=1))
        self.assertEqual(cm.exception.status_code, 422)

    def test_client_time(self):
        end = self.now-timedelta(minutes=1)
        self.assertEqual(self.run_complete([None, None, None, None], end).ended_at, end)


class AdminTests(unittest.TestCase):
    def test_last_admin(self):
        db = MagicMock()
        db.scalar.return_value = 1
        actor = SimpleNamespace(role=UserRole.ADMIN)
        with patch.object(admin, 'lock_role_changes'), patch.object(admin, 'get_user', return_value=actor):
            with self.assertRaises(HTTPException) as cm:
                admin.change_role(db, 1, UserRole.USER, 1)
        self.assertEqual(cm.exception.status_code, 409)
        db.commit.assert_not_called()


if __name__ == '__main__':
    unittest.main()
