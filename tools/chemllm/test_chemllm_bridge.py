#!/usr/bin/env python3
"""
Unit and integration test suite for ChemLLM-7B Ollama Bridge.
"""

import sys
import os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unittest
from chemllm_bridge import ChemLLMBridge

class TestChemLLMBridge(unittest.TestCase):
    def setUp(self):
        self.bridge = ChemLLMBridge(timeout_seconds=2.0)

    def test_fallback_spectrum_format(self):
        """Verifies that offline fallback spectrum adheres strictly to FChemicalSpectrumData schema."""
        result = self.bridge._generate_fallback_spectrum("Acetone", "1H-NMR")
        self.assertEqual(result["compound_id"], "Acetone")
        self.assertEqual(result["spectrum_type"], "1H-NMR")
        self.assertTrue(result["is_offline_fallback"])
        self.assertTrue(len(result["peaks"]) > 0)
        first_peak = result["peaks"][0]
        self.assertIn("shift_ppm", first_peak)
        self.assertIn("intensity", first_peak)
        self.assertIn("multiplicity", first_peak)
        self.assertIn("integration", first_peak)

    def test_fallback_reaction_format(self):
        """Verifies that offline fallback reaction adheres to reaction prediction schema."""
        result = self.bridge._generate_fallback_reaction("Benzene", "Nitric Acid")
        self.assertIn("reaction_name", result)
        self.assertIn("thermodynamics", result)
        self.assertIn("safety", result)
        self.assertTrue(result["thermodynamics"]["is_exothermic"])
        self.assertIn("predicted_yield_percent", result["products"][0])

    def test_query_spectral_prediction_graceful(self):
        """Tests that query_spectral_prediction returns valid JSON without throwing, even if Ollama is offline."""
        result = self.bridge.query_spectral_prediction("Ethanol", "1H-NMR")
        self.assertIsInstance(result, dict)
        self.assertIn("peaks", result)

if __name__ == "__main__":
    unittest.main()
