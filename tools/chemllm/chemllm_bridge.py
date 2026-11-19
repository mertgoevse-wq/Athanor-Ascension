#!/usr/bin/env python3
"""
ChemLLM-7B Ollama Bridge for Athanor Ascension: Labcraft
Connects Unreal Engine 5.4 chemistry simulation, ChemBox sandbox reactor,
and 8-Axis Psychometric Radar to local ChemLLM-7B via Ollama.
"""

import sys
import json
import urllib.request
import urllib.error
import time
from typing import Dict, Any, List, Optional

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
        return self._generate_fallback_spectrum(compound_name_or_smiles, spectrum_type)

    def query_chembox_reaction(self, reactants: List[str], conditions: str = "298.15 K, 1.0 bar, Ethanol solvent") -> Dict[str, Any]:
        """Universal Sandbox/Creative Mode reaction prediction for any arbitrary real-world chemicals."""
        reactants_str = ", ".join(reactants)
        prompt = f"""Simulate the universal chemical reaction in ChemBox Creative Mode between: {reactants_str} under {conditions}.
Output pure JSON strictly matching this schema:
{{
  "module": "chembox_reaction_engine",
  "reaction_name": "Predicted Chemical Reaction",
  "is_chembox_creative_valid": true,
  "reactants": [{{"name": "{reactants[0] if reactants else 'Unknown'}", "moles": 1.0}}],
  "products": [
    {{"name": "Product Name", "smiles": "Product SMILES", "molar_mass": 100.0, "predicted_yield_pct": 85.0}}
  ],
  "thermodynamics": {{
    "enthalpy_delta_h_kj_per_mol": -35.0,
    "activation_energy_ea_kj_per_mol": 52.0,
    "is_exothermic": true,
    "thermal_runaway_risk": "Low"
  }},
  "physical_phenomenology": {{
    "color_transition": "Colorless to pale yellow",
    "phase_changes": ["Liquid to crystalline precipitate"],
    "gas_evolution": []
  }},
  "safety": {{
    "ghs_hazard_codes": ["H315", "H319"],
    "required_ppe_level": 2
  }}
}}"""
        response_json = self._send_ollama_generate(prompt)
        if response_json:
            return response_json
        return self._generate_fallback_chembox_reaction(reactants)

    def query_psychometric_radar_evaluation(self, current_radar: Dict[str, float], recent_actions: List[str]) -> Dict[str, Any]:
        """Evaluates player psychometric radar shifts and dominant archetype based on recent lab actions."""
        prompt = f"""Evaluate player actions: {json.dumps(recent_actions)} against current 8-axis radar: {json.dumps(current_radar)}.
Output pure JSON strictly matching this schema:
{{
  "module": "psychometric_profiler",
  "radar_diagram": {{
    "empirical_rigor": 85.0,
    "safety_discipline": 90.0,
    "intellectual_curiosity": 75.0,
    "social_diplomacy": 60.0,
    "stress_resilience": 80.0,
    "physical_dexterity": 88.0,
    "clandestine_discretion": 30.0,
    "spagyric_attunement": 82.0
  }},
  "dominant_archetype": "Rigorous Spagyric Academic",
  "radar_spikes": ["safety_discipline", "physical_dexterity"],
  "radar_deficits": ["clandestine_discretion"],
  "recommended_quests": [
    {{
      "quest_id": "QUEST-001",
      "title": "Purification Protocol",
      "quest_giver": "Senior Master Vance",
      "dialogue_hook": "Your hands are steady. Undertake this synthesis.",
      "objectives": ["Synthesize reagent with >95% purity"],
      "rewards": {{"xp_spagyric": 5000, "gold_florins": 500}}
    }}
  ]
}}"""
        response_json = self._send_ollama_generate(prompt)
        if response_json:
            return response_json
        return self._generate_fallback_psychometric(current_radar, recent_actions)

    def query_npc_adaptive_dialogue(self, npc_id: str, player_radar: Dict[str, float], context: str) -> Dict[str, Any]:
        """Generates dynamic NPC dialogue tailored to the player's 8-axis personality profile."""
        prompt = f"""Generate dynamic dialogue for NPC: {npc_id} encountering player with radar profile: {json.dumps(player_radar)} in context: {context}.
Output pure JSON matching this schema:
{{
  "module": "npc_dialogue_engine",
  "npc_id": "{npc_id}",
  "npc_attitude": "Respectful and cautious",
  "dialogue_text": "I notice your precision and careful handling of reagents.",
  "barter_price_modifier": 0.95,
  "dialogue_options": [
    {{"choice_id": "CHOICE-1", "text": "Let us discuss business.", "radar_affinity": "empirical_rigor"}},
    {{"choice_id": "CHOICE-2", "text": "Are your storage protocols up to code?", "radar_affinity": "safety_discipline"}}
  ]
}}"""
        response_json = self._send_ollama_generate(prompt)
        if response_json:
            return response_json
        return self._generate_fallback_dialogue(npc_id, player_radar)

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

    def _generate_fallback_chembox_reaction(self, reactants: List[str]) -> Dict[str, Any]:
        """Deterministic ChemBox creative reaction fallback."""
        primary = reactants[0] if reactants else "Chemical A"
        secondary = reactants[1] if len(reactants) > 1 else "Chemical B"
        return {
            "module": "chembox_reaction_engine",
            "reaction_name": f"Universal Condensation of {primary} + {secondary}",
            "is_chembox_creative_valid": True,
            "is_offline_fallback": True,
            "reactants": [{"name": primary, "moles": 1.0}, {"name": secondary, "moles": 1.0}],
            "products": [
                {
                    "name": f"Adduct ({primary}-{secondary})",
                    "smiles": "CC(=O)OC1=CC=CC=C1C(=O)O",
                    "molar_mass": 180.16,
                    "predicted_yield_pct": 88.0
                }
            ],
            "thermodynamics": {
                "enthalpy_delta_h_kj_per_mol": -22.5,
                "activation_energy_ea_kj_per_mol": 48.0,
                "is_exothermic": True,
                "thermal_runaway_risk": "Low"
            },
            "physical_phenomenology": {
                "color_transition": "Transparent solution turns opalescent turquoise",
                "phase_changes": ["Fine crystalline precipitation"],
                "gas_evolution": []
            },
            "safety": {
                "ghs_hazard_codes": ["H315", "H319"],
                "required_ppe_level": 2
            }
        }

    def _generate_fallback_psychometric(self, current_radar: Dict[str, float], recent_actions: List[str]) -> Dict[str, Any]:
        """Deterministic psychometric fallback with slight iterative tuning."""
        updated = dict(current_radar)
        # Apply gentle heuristic drift
        updated["empirical_rigor"] = min(100.0, updated.get("empirical_rigor", 50.0) + 1.5)
        updated["safety_discipline"] = min(100.0, updated.get("safety_discipline", 50.0) + 1.0)
        return {
            "module": "psychometric_profiler",
            "is_offline_fallback": True,
            "radar_diagram": updated,
            "dominant_archetype": "Rigorous Natural Philosopher",
            "radar_spikes": ["empirical_rigor", "safety_discipline"],
            "radar_deficits": ["clandestine_discretion"],
            "recommended_quests": [
                {
                    "quest_id": "QUEST-AUTO-01",
                    "title": "The Distillation of Red Mercury",
                    "quest_giver": "Guildmaster Hermes",
                    "dialogue_hook": "Your hands are steady and your vessel maintenance is exemplary. The Guild grants you access to Red Mercury distillation.",
                    "objectives": ["Perform vacuum distillation of cinnabar-sulfur adduct", "Obtain >96% purity"],
                    "rewards": {"xp_spagyric_alchemy": 6000, "gold_florins": 750}
                }
            ]
        }

    def _generate_fallback_dialogue(self, npc_id: str, player_radar: Dict[str, float]) -> Dict[str, Any]:
        """Deterministic NPC dialogue fallback."""
        return {
            "module": "npc_dialogue_engine",
            "npc_id": npc_id,
            "is_offline_fallback": True,
            "npc_attitude": "Respectful",
            "dialogue_text": "Greetings, Alchemist. I see from your pristine coat and steady eyes that you take your laboratory work seriously.",
            "barter_price_modifier": 0.95,
            "dialogue_options": [
                {"choice_id": "CHOICE-1", "text": "Show me your rarest reagents.", "radar_affinity": "intellectual_curiosity"},
                {"choice_id": "CHOICE-2", "text": "Are these glass flasks annealed properly?", "radar_affinity": "safety_discipline"}
            ]
        }

if __name__ == "__main__":
    bridge = ChemLLMBridge()
    print("Testing Extended ChemLLM-7B Bridge...")
    status = bridge.check_connection()
    print(f"Status: {status}")

    print("\nTesting ChemBox Universal Reaction...")
    res = bridge.query_chembox_reaction(["Salicylic Acid", "Acetic Anhydride"])
    print(f"ChemBox Reaction: {res.get('reaction_name')}")

    print("\nTesting Psychometric Radar Evaluation...")
    radar_in = {"empirical_rigor": 75.0, "safety_discipline": 80.0, "intellectual_curiosity": 65.0,
                "social_diplomacy": 50.0, "stress_resilience": 70.0, "physical_dexterity": 85.0,
                "clandestine_discretion": 20.0, "spagyric_attunement": 60.0}
    eval_res = bridge.query_psychometric_radar_evaluation(radar_in, ["Titrated with 0.01 mL precision", "Neutralized acid spill"])
    print(f"Dominant Archetype: {eval_res.get('dominant_archetype')}")
