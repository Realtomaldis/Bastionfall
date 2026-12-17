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
        for label in "Run Idle Walk Cut Reverse Guard Parry Counter Loose Salute Kneel Rebound ReboundBack Stagger".split():
            name = "BH_Archer_Armature_" + label
            take = Mock()
            take.get_name.return_value = name
            take.get_path_name.return_value = f"/Game/Company/Archer/{name}.{name}"
            self.takes.append(take)

    def save(self, take):
        folder = self.content / "Company" / take.get_path_name().split("/")[3]
        folder.mkdir(parents=True, exist_ok=True)
        (folder / (take.get_name() + ".uasset")).write_bytes(bytes(8))

    def test_every_take_saved_only_sprint_retimed(self):
        save_takes(self.content, "Archer", self.takes, self.save)
        self.assertEqual(len(list(self.content.rglob("*.uasset"))), 14)
        self.takes[0].set_editor_property.assert_called_once_with("rate_scale", 430 * 16 / (155 * 30))
        for take in self.takes[1:]:
            take.set_editor_property.assert_not_called()

    def test_run_only_persistence_is_rejected(self):
        self.save(self.takes[0])
        with self.assertRaisesRegex(RuntimeError, "Idle"):
            save_takes(self.content, "Archer", self.takes, lambda take: True)

    def test_missing_import_is_named(self):
        with self.assertRaisesRegex(RuntimeError, "kneel"):
            save_takes(self.content, "Archer", [t for t in self.takes if not t.get_name().endswith("_Kneel")], self.save)

    def raider_takes(self, role):
        labels = "Idle Walk Run Cut Reverse Guard Parry Counter Rebound ReboundBack Stagger Fall".split()
        if role == "Wisp":
            labels.append("Loose")
        takes = {}
        for label in labels:
            name = f"BH_{role}_Armature_{label}"
            take = Mock()
            take.get_name.return_value = name
            take.get_path_name.return_value = f"/Game/Company/{role}/{name}.{name}"
            takes[label] = take
        return takes

    def test_enemy_sets_and_stride_speeds(self):
        for role, speed, scale, stride in (("Waxbound", 232, 1., .94), ("Wisp", 205, .91, 1.06),
                                          ("Warden", 280, 1.32, .78)):
            with self.subTest(role=role):
                takes = self.raider_takes(role)
                save_takes(self.content, role, takes.values(), self.save)
                channel, rate = takes["Run"].set_editor_property.call_args.args
                self.assertEqual(channel, "rate_scale")
                self.assertAlmostEqual(rate * scale * stride * 155 * 30 / 16, speed)
                takes["Fall"].set_editor_property.assert_not_called()
                takes["Counter"].set_editor_property.assert_not_called()

    def test_wisp_release_and_enemy_falls_are_required(self):
        for role, label in (("Wisp", "Loose"), ("Warden", "Fall"), ("Waxbound", "Stagger")):
            takes = self.raider_takes(role)
            del takes[label]
            with self.assertRaisesRegex(RuntimeError, label.lower()):
                save_takes(self.content, role, takes.values(), self.save)
