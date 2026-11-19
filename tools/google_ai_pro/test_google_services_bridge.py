#!/usr/bin/env python3
"""
Unit tests for Google AI Pro Services Bridge.
"""

import sys
import os
import unittest
import json
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from google_services_bridge import GoogleAIProBridge

class TestGoogleAIProBridge(unittest.TestCase):
    def setUp(self):
        self.temp_dir = tempfile.TemporaryDirectory()
        self.fake_creds = os.path.join(self.temp_dir.name, "credentials.json")
        with open(self.fake_creds, "w", encoding="utf-8") as f:
            json.dump({
                "accessToken": "fake_test_token_123",
                "refreshToken": "fake_refresh_token_456",
                "projectId": "athanor-labcraft-pro"
            }, f)

    def tearDown(self):
        self.temp_dir.cleanup()

    def test_credential_loading(self):
        """Verifies that credentials are correctly parsed from JSON."""
        bridge = GoogleAIProBridge(credentials_path=self.fake_creds)
        self.assertEqual(bridge.access_token, "fake_test_token_123")
        self.assertEqual(bridge.project_id, "athanor-labcraft-pro")

    def test_status_structure(self):
        """Verifies status payload schema."""
        bridge = GoogleAIProBridge(credentials_path=self.fake_creds)
        status = bridge.get_status()
        self.assertTrue(status["credentials_file_found"])
        self.assertTrue(status["access_token_present"])
        self.assertEqual(status["project_id"], "athanor-labcraft-pro")
        self.assertIn("google_ai_pro_models", status)

    def test_character_manifest_generation(self):
        """Verifies that prompts manifest contains all required construct archetypes and UE5 settings."""
        bridge = GoogleAIProBridge(credentials_path=self.fake_creds)
        manifest = bridge.generate_character_asset_prompts()
        self.assertEqual(manifest["target_engine"], "Unreal Engine 5.4 (Nanite/Lumen)")
        characters = {c["id"]: c for c in manifest["characters"]}
        self.assertIn("CONSTRUCT-CARRIER-01", characters)
        self.assertIn("CONSTRUCT-CRYO-NIXIE-02", characters)
        self.assertIn("CONSTRUCT-SALAMANDER-03", characters)
        self.assertIn("PLAYER-ALCHEMIST-01", characters)

        for char_id, char_data in characters.items():
            self.assertIn("imagen3_prompt", char_data)
            self.assertIn("veo_cinematic_prompt", char_data)
            self.assertTrue(len(char_data["imagen3_prompt"]) > 50)
            self.assertTrue(len(char_data["veo_cinematic_prompt"]) > 50)

    def test_manifest_file_saving(self):
        """Verifies manifest persistence to custom path."""
        bridge = GoogleAIProBridge(credentials_path=self.fake_creds)
        out_path = os.path.join(self.temp_dir.name, "test_manifest.json")
        saved_file = bridge.save_prompts_manifest(output_path=out_path)
        self.assertTrue(os.path.exists(saved_file))
        with open(saved_file, "r", encoding="utf-8") as f:
            loaded = json.load(f)
            self.assertEqual(len(loaded["characters"]), 4)

if __name__ == "__main__":
    unittest.main()
