#!/usr/bin/env python3
"""
Unit and integration test suite for extended ChemLLM-7B Ollama Bridge.
"""

import sys
import os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unittest
from chemllm_bridge import ChemLLMBridge

class TestChemLLMBridgeExtended(unittest.TestCase):
    def setUp(self):
        self.bridge = ChemLLMBridge(timeout_seconds=2.0)

    def test_chembox_universal_reaction(self):
        """Verifies universal ChemBox creative mode reaction generation."""
        res = self.bridge.query_chembox_reaction(["Red Mercury Precursor", "Azure Sulfur"])
        self.assertIn("module", res)
        self.assertEqual(res["module"], "chembox_reaction_engine")
        self.assertTrue(res["is_chembox_creative_valid"])
        self.assertIn("thermodynamics", res)
        self.assertIn("safety", res)

    def test_psychometric_radar_evaluation(self):
        """Verifies 8-axis psychometric radar update and quest recommendations."""
        radar = {
            "empirical_rigor": 80.0,
            "safety_discipline": 85.0,
            "intellectual_curiosity": 70.0,
            "social_diplomacy": 55.0,
            "stress_resilience": 75.0,
            "physical_dexterity": 90.0,
            "clandestine_discretion": 25.0,
            "spagyric_attunement": 80.0
        }
        res = self.bridge.query_psychometric_radar_evaluation(radar, ["Zero contamination run"])
        self.assertIn("radar_diagram", res)
        self.assertEqual(len(res["radar_diagram"]), 8)
        self.assertIn("dominant_archetype", res)
        self.assertTrue(len(res["recommended_quests"]) > 0)

    def test_npc_adaptive_dialogue(self):
        """Verifies NPC dialogue adaptation based on player radar."""
        radar = {"empirical_rigor": 90.0, "safety_discipline": 95.0}
        res = self.bridge.query_npc_adaptive_dialogue("NPC-VANCE", radar, "Laboratory Inspection")
        self.assertIn("dialogue_text", res)
        self.assertIn("barter_price_modifier", res)
        self.assertTrue(len(res["dialogue_options"]) > 0)

if __name__ == "__main__":
    unittest.main()
