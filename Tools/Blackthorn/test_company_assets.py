from pathlib import Path
from tempfile import TemporaryDirectory
from unittest import TestCase
from unittest.mock import Mock

from company_assets import save_takes


class CompanyPackages(TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.content = Path(tmp.name)
        self.takes = []
        for label in "Run Idle Walk Cut Reverse Guard Parry Counter Loose Salute Kneel".split():
            name = "BH_Archer_Armature_" + label
            take = Mock()
            take.get_name.return_value = name
            take.get_path_name.return_value = f"/Game/Company/Archer/{name}.{name}"
            self.takes.append(take)

    def save(self, take):
        folder = self.content / "Company" / "Archer"
        folder.mkdir(parents=True, exist_ok=True)
        (folder / (take.get_name() + ".uasset")).write_bytes(bytes(8))

    def test_every_take_saved_only_sprint_retimed(self):
        save_takes(self.content, "Archer", self.takes, self.save)
        self.assertEqual(len(list(self.content.rglob("*.uasset"))), 11)
        self.takes[0].set_editor_property.assert_called_once_with("rate_scale", 430 * 16 / (155 * 30))
        for take in self.takes[1:]:
            take.set_editor_property.assert_not_called()

    def test_run_only_persistence_is_rejected(self):
        self.save(self.takes[0])
        with self.assertRaisesRegex(RuntimeError, "Idle"):
            save_takes(self.content, "Archer", self.takes, lambda take: True)

    def test_missing_import_is_named(self):
        with self.assertRaisesRegex(RuntimeError, "kneel"):
            save_takes(self.content, "Archer", self.takes[:-1], self.save)
