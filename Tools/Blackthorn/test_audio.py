"""The launcher needs every cue before either a new or existing level opens."""
from pathlib import Path
import unittest
import wave


class SoundBankTest(unittest.TestCase):
    def test_bank(self):
        folder = Path(__file__).resolve().parents[2] / "Audio"
        music = {"Lanterns": 60, "AshMarch": 48}
        effects = set(("Castle Barracks Chapel Food Smith Hire Bless Forge Heal Choose Close Denied Page "
                       "Alarm Step0 Step1 Step2 Crack0 Crack1 Crack2 Fall Salute Strike Loose Down Rally Sweep Lunge Buckler Ring Rivet Crush Fletch Kindle Cinder").split())
        self.assertEqual({p.stem for p in folder.glob("*.wav")}, effects | set(music))
        for name in effects | set(music):
            with self.subTest(name=name), wave.open(str(folder / (name + ".wav"))) as clip:
                self.assertEqual(clip.getnchannels(), 2 if name in music else 1)
                self.assertEqual(clip.getframerate(), 32000)
                self.assertEqual(clip.getsampwidth(), 2)
                if name in music:
                    self.assertEqual(clip.getnframes(), 32000 * music[name])
                data = clip.readframes(clip.getnframes())
                self.assertEqual(len(data), clip.getnframes() * 2 * clip.getnchannels())
                self.assertTrue(any(data))
