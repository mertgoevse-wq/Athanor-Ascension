#!/usr/bin/env python3
"""
ChemLLM-7B Ollama Bridge for Athanor Ascension: Labcraft
Connects Unreal Engine 5.4 chemistry simulation to local ChemLLM-7B via Ollama.
"""

import sys
import json
import urllib.request
import urllib.error
import time
from typing import Dict, Any, Optional

DEFAULT_OLLAMA_URL = "http://localhost:11434"
DEFAULT_MODEL = "chemllm:7b"

class ChemLLMBridge:
    def __init__(self, base_url: str = DEFAULT_OLLAMA_URL, model: str = DEFAULT_MODEL, timeout_seconds: float = 30.0):
        self.base_url = base_url.rstrip("/")
        self.model = model
        self.timeout = timeout_seconds
        self.is_connected = False
        self.active_model = model

    def check_connection(self) -> Dict[str, Any]:
        """Queries Ollama /api/tags to verify model availability and auto-resolves ChemLLM tag."""
        url = f"{self.base_url}/api/tags"
        try:
            req = urllib.request.Request(url, headers={"User-Agent": "AthanorLabcraft/1.0"})
            with urllib.request.urlopen(req, timeout=3.0) as response:
                if response.status == 200:
                    data = json.loads(response.read().decode("utf-8"))
                    models = [m.get("name", "") for m in data.get("models", [])]
                    self.is_connected = True

                    # Auto-detect exact or HuggingFace/custom ChemLLM tag
                    resolved_model = None
                    for m in models:
                        if "chemllm" in m.lower():
                            resolved_model = m
                            break

                    if resolved_model:
                        self.active_model = resolved_model

                    return {
                        "connected": True,
                        "available_models": models,
                        "active_model": self.active_model,
                        "target_model_found": resolved_model is not None
                    }
        except Exception as e:
            self.is_connected = False
            return {
                "connected": False,
                "error": str(e),
                "target_model_found": False
            }
        return {"connected": False, "target_model_found": False}

    def query_spectral_prediction(self, compound_name_or_smiles: str, spectrum_type: str = "1H-NMR") -> Dict[str, Any]:
        """Queries ChemLLM for analytical spectral peak predictions."""
        prompt = f"""Predict the {spectrum_type} spectrum for: {compound_name_or_smiles}.
Output pure JSON matching this schema:
{{
  "compound_id": "{compound_name_or_smiles}",
  "spectrum_type": "{spectrum_type}",
  "solvent": "CDCl3",
  "peaks": [
    {{"shift_ppm": 2.1, "intensity": 100.0, "multiplicity": "s", "integration": 3.0, "assignment": "Functional group"}}
  ]
}}"""

        response_json = self._send_ollama_generate(prompt)
        if response_json:
            return response_json

        # Fallback to analytical heuristic if Ollama is unreachable
        return self._generate_fallback_spectrum(compound_name_or_smiles, spectrum_type)

    def query_reaction_pathway(self, reactant_a: str, reactant_b: str, conditions: str = "298 K, 1 atm") -> Dict[str, Any]:
        """Predicts reaction products, thermochemistry, and hazards."""
        prompt = f"""Predict the reaction between Reactant A: {reactant_a} and Reactant B: {reactant_b} under conditions: {conditions}.
Output pure JSON matching this schema:
{{
  "reaction_name": "Predicted Reaction",
  "reactants": ["{reactant_a}", "{reactant_b}"],
  "products": [
    {{"name": "Product Name", "smiles": "Product SMILES", "molar_mass_g_per_mol": 100.0, "predicted_yield_percent": 85.0}}
  ],
  "thermodynamics": {{
    "enthalpy_delta_h_kj_per_mol": -25.0,
    "activation_energy_ea_kj_per_mol": 45.0,
    "is_exothermic": true,
    "runaway_risk": "Low"
  }},
  "safety": {{
    "ghs_codes": ["H315", "H319"],
    "evolved_gases": [],
    "required_ppe_level": 1
  }}
}}"""

        response_json = self._send_ollama_generate(prompt)
        if response_json:
            return response_json

        return self._generate_fallback_reaction(reactant_a, reactant_b)

    def _send_ollama_generate(self, prompt: str) -> Optional[Dict[str, Any]]:
        """Sends prompt to Ollama /api/generate with stream=false."""
        if not self.is_connected:
            self.check_connection()

        url = f"{self.base_url}/api/generate"
        payload = {
            "model": self.active_model,
            "prompt": prompt,
            "stream": False,
            "format": "json",
            "options": {
                "temperature": 0.05,
                "top_p": 0.90
            }
        }

        try:
            req_data = json.dumps(payload).encode("utf-8")
            req = urllib.request.Request(
                url,
                data=req_data,
                headers={"Content-Type": "application/json", "User-Agent": "AthanorLabcraft/1.0"}
            )
            with urllib.request.urlopen(req, timeout=self.timeout) as response:
                if response.status == 200:
                    raw_body = json.loads(response.read().decode("utf-8"))
                    text_response = raw_body.get("response", "").strip()
                    # Parse JSON from response
                    return json.loads(text_response)
        except Exception:
            return None
        return None

    def _generate_fallback_spectrum(self, compound_id: str, spectrum_type: str) -> Dict[str, Any]:
        """Deterministic physical fallback when Ollama is offline."""
        return {
            "compound_id": compound_id,
            "spectrum_type": spectrum_type,
            "solvent": "CDCl3",
            "is_offline_fallback": True,
            "peaks": [
                {"shift_ppm": 1.25, "intensity": 80.0, "multiplicity": "s", "integration": 3.0, "assignment": "Terminal Alkyl CH3 (Heuristic)"},
                {"shift_ppm": 3.45, "intensity": 65.0, "multiplicity": "q", "integration": 2.0, "assignment": "Methylene O-CH2 (Heuristic)"}
            ]
        }

    def _generate_fallback_reaction(self, reactant_a: str, reactant_b: str) -> Dict[str, Any]:
        """Deterministic reaction fallback."""
        return {
            "reaction_name": f"Condensation/Addition of {reactant_a} + {reactant_b}",
            "is_offline_fallback": True,
            "reactants": [reactant_a, reactant_b],
            "products": [
                {
                    "name": f"Adduct ({reactant_a}-{reactant_b})",
                    "smiles": "CC(=O)OC1=CC=CC=C1C(=O)O",
                    "molar_mass_g_per_mol": 180.16,
                    "predicted_yield_percent": 82.0
                }
            ],
            "thermodynamics": {
                "enthalpy_delta_h_kj_per_mol": -18.5,
                "activation_energy_ea_kj_per_mol": 52.0,
                "is_exothermic": True,
                "runaway_risk": "Low"
            },
            "safety": {
                "ghs_codes": ["H315", "H319"],
                "evolved_gases": [],
                "required_ppe_level": 2
            }
        }

if __name__ == "__main__":
    bridge = ChemLLMBridge()
    print("Testing ChemLLM-7B Ollama Bridge...")
    status = bridge.check_connection()
    print(f"Ollama Connection Status: {status}")

    print("\nQuerying 1H-NMR for Ethanol...")
    spec = bridge.query_spectral_prediction("Ethanol (CCO)", "1H-NMR")
    print(json.dumps(spec, indent=2))
