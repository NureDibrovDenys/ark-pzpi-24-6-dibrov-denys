import unittest
from datetime import datetime, timedelta, timezone
from io import BytesIO
from fastapi import HTTPException, UploadFile
from pydantic import ValidationError
from app.schemas.service_session import ServiceSessionCreate, ServiceSessionUpdate, ServiceSessionComplete
from app.schemas.admin import SettingsUpdate, UserRoleUpdate
from app.services.service_photo_storage import save_photo_file


class ValidationTests(unittest.TestCase):
    def test_create_default(self):
        self.assertLessEqual(ServiceSessionCreate().started_at, datetime.now(timezone.utc))

    def test_create_rejects_end(self):
        with self.assertRaises(ValidationError):
            ServiceSessionCreate(ended_at=None)

    def test_create_rejects_future(self):
        with self.assertRaises(ValidationError):
            ServiceSessionCreate(started_at=datetime.now(timezone.utc) + timedelta(days=1))

    def test_update_rejects_end(self):
        with self.assertRaises(ValidationError):
            ServiceSessionUpdate(started_at=datetime.now(timezone.utc), description=None, ended_at=None)

    def test_complete_optional_time(self):
        self.assertIsNone(ServiceSessionComplete().ended_at)

    def test_complete_requires_timezone(self):
        with self.assertRaises(ValidationError):
            ServiceSessionComplete(ended_at='2026-11-01T10:00:00')

    def test_settings_range(self):
        for value in (0, 11, '2', True):
            with self.subTest(value=value), self.assertRaises(ValidationError):
                SettingsUpdate(max_photo_size_mib=value)
        self.assertEqual(SettingsUpdate(max_photo_size_mib=1).max_photo_size_mib, 1)

    def test_role_enum(self):
        with self.assertRaises(ValidationError):
            UserRoleUpdate(role='root')

    def test_photo_limit(self):
        with self.assertRaises(HTTPException) as cm:
            save_photo_file(UploadFile(file=BytesIO(b'x' * (1024*1024+1))), max_size_mib=1)
        self.assertEqual(cm.exception.status_code, 413)

    def test_empty_photo(self):
        with self.assertRaises(HTTPException) as cm:
            save_photo_file(UploadFile(file=BytesIO(b'')))
        self.assertEqual(cm.exception.status_code, 422)


if __name__ == '__main__':
    unittest.main()
