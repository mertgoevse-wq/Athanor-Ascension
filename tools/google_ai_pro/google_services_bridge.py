#!/usr/bin/env python3
"""
Google AI Pro Services Bridge for Athanor Ascension: Labcraft
Connects Google AI Pro (Gemini 4/3.8, Imagen 3, Google Veo) to Unreal Engine 5.4 asset pipelines.
Supports OAuth credential resolution via claude-media-bridge, Antigravity CLI (agy), and REST endpoints.
"""

import os
import sys
import json
import shutil
import subprocess
import urllib.request
import urllib.error
from typing import Dict, Any, List, Optional
from pathlib import Path

DEFAULT_CREDENTIALS_PATH = os.path.expanduser("~/.config/claude-media-bridge/credentials.json")
AGY_DEFAULT_PATH = os.path.expandvars(r"%LOCALAPPDATA%\agy\bin\agy.exe")

class GoogleAIProBridge:
    def __init__(self, credentials_path: str = DEFAULT_CREDENTIALS_PATH):
        self.credentials_path = credentials_path
        self.access_token: Optional[str] = None
        self.refresh_token: Optional[str] = None
        self.project_id: Optional[str] = None
        self.agy_path = self._resolve_agy()
        self._load_credentials()

    def _resolve_agy(self) -> Optional[str]:
        """Locates the Antigravity CLI binary for Google AI Pro safely without shell=True."""
        if os.path.exists(AGY_DEFAULT_PATH):
            return AGY_DEFAULT_PATH
        # Check PATH using standard shutil
        resolved = shutil.which("agy")
        if resolved:
            return resolved
        return None

    def _load_credentials(self) -> bool:
        """Loads OAuth access/refresh tokens if present."""
        if os.path.exists(self.credentials_path):
            try:
                with open(self.credentials_path, "r", encoding="utf-8") as f:
                    data = json.load(f)
                    self.access_token = data.get("accessToken")
                    self.refresh_token = data.get("refreshToken")
                    self.project_id = data.get("projectId")
                    return True
            except Exception:
                pass
        # Fallback to environment variables
        self.access_token = os.environ.get("GOOGLE_ACCESS_TOKEN") or os.environ.get("GEMINI_API_KEY")
        return self.access_token is not None

    def get_status(self) -> Dict[str, Any]:
        """Inspects connection status and available services."""
        agy_available = self.agy_path is not None and os.path.exists(self.agy_path)
        agy_models = []
        if agy_available:
            try:
                res = subprocess.run([self.agy_path, "models"], capture_output=True, text=True, timeout=5)
                if res.returncode == 0:
                    for line in res.stdout.strip().splitlines():
                        parts = line.split("\t")
                        if len(parts) >= 1:
                            agy_models.append(parts[0].strip())
            except Exception:
                pass

        return {
            "credentials_file_found": os.path.exists(self.credentials_path),
            "access_token_present": self.access_token is not None,
            "project_id": self.project_id,
            "antigravity_cli_available": agy_available,
            "antigravity_cli_path": self.agy_path,
            "google_ai_pro_models": agy_models
        }

    def generate_character_asset_prompts(self) -> Dict[str, Any]:
        """
        Builds production-grade prompts for Imagen 3 and Google Veo
        to generate Spagyric Anima Summoning companion assets and Alchemist characters.
        """
        manifest = {
            "version": "1.0.0",
            "target_engine": "Unreal Engine 5.4 (Nanite/Lumen)",
            "art_style": "Dark Academia Scientific Realism with Spagyric Luminescence",
            "characters": [
                {
                    "id": "CONSTRUCT-CARRIER-01",
                    "name": "Vitreous Carrier (Beast of Burden)",
                    "asset_type": "3D Creature Concept & Orthographic Sheet",
                    "imagen3_prompt": (
                        "Ultra-detailed orthographic model sheet, full-body turnarounds of a Spagyric Vitreous Carrier construct. "
                        "Quadrupedal clockwork pack beast crafted from hand-blown thick borosilicate glass tubing, polished bronze fittings, "
                        "and cast iron armature. Internal glowing cyan chemical solution circulating through visible condenser coils and helical flasks. "
                        "Equipped with brass reagent panniers carrying 30 sealed chemical ampoules and lead pigs. Neutral studio lighting, diffuse shadow, "
                        "8k resolution, Unreal Engine 5 Nanite concept art, cinematic realism, octane render."
                    ),
                    "veo_cinematic_prompt": (
                        "Cinematic 60fps 4k close-up camera tracking shot inside a Victorian alchemical laboratory. A Vitreous Carrier quadruped construct "
                        "composed of thick borosilicate glassware and polished brass joints steps forward onto stone tile flooring. Inside its glass torso, "
                        "luminescent blue and amber chemical reagents swirl through condensing coils with microscopic boiling bubbles. Volumetric dust motes "
                        "float through god rays. Realistic glassware refraction and caustics, cinematic depth of field."
                    )
                },
                {
                    "id": "CONSTRUCT-CRYO-NIXIE-02",
                    "name": "Cryo-Nixie (Endothermic Heat Sink)",
                    "asset_type": "Elemental Companion Concept",
                    "imagen3_prompt": (
                        "High-resolution concept art of a Cryo-Nixie spagyric companion. An ethereal humanoid spirit coalesced from dense liquefied argon, "
                        "crystalline ice dendrites, and frosted quartz ampoules. Shimmering sub-zero vapor clouds cascading from its floating fingertips. "
                        "Hovering above a frosty lab bench covered in rime. Photorealistic subsurface scattering on semi-transparent liquid nitrogen body, "
                        "dark gothic laboratory background, cinematic lighting, 8k."
                    ),
                    "veo_cinematic_prompt": (
                        "Dramatic slow-motion cinematic video in 4k. A runaway chemical reactor reaches red-hot 900 Kelvin and begins whistling. Suddenly, "
                        "a Cryo-Nixie construct manifests from a condensing mist flask, enveloping the boiling flask in a vortex of sub-zero liquid nitrogen "
                        "vapor. Frost instantly creeps across the glass surface, calming the reaction and turning the bubbling liquid into still crystalline glass. "
                        "Hyper-realistic thermodynamics, thermal camera visual cues, cinematic sound design."
                    )
                },
                {
                    "id": "CONSTRUCT-SALAMANDER-03",
                    "name": "Pyrosol Salamander (Thermal Incinerator)",
                    "asset_type": "Thermodynamic Companion Concept",
                    "imagen3_prompt": (
                        "Orthographic character sheet of a Pyrosol Salamander alchemical construct. An amphibian-shaped creature formed of glowing orange basalt "
                        "rock, molten borate glass veins, and a ceramic crucible heart burning at 1800 Kelvin. Emitting soft orange thermal caustics. "
                        "Surrounded by heat shimmer and micro-ember particle embers. Studio render, isolated, 8k PBR material reference."
                    ),
                    "veo_cinematic_prompt": (
                        "Cinematic macro shot of an alchemical forge. A Pyrosol Salamander emerges from an open muffle furnace, its crystalline basalt skin "
                        "pulsing with molten internal fire. It exhales a focused plasma torch onto a platinum crucible, rapidly fusing rare earth salts "
                        "into a scintillating optical bead. Photorealistic flame dynamics, heat distortion, Unreal Engine 5 Lumen lighting."
                    )
                },
                {
                    "id": "PLAYER-ALCHEMIST-01",
                    "name": "Master Alchemist Practitioner",
                    "asset_type": "Hero Character Model Sheet",
                    "imagen3_prompt": (
                        "Full-body orthographic turnaround of an elite chemical researcher and spagyric master. Wearing heavy leather apron with brass "
                        "reagent racks, reinforced butyl rubber gauntlets, brass-rimmed optical spectroscopy goggles with interchangeable quartz lenses, "
                        "and a dual-filter particulate respirator mask. Vintage lab coat with subtle acid splash burns and frayed hems. "
                        "Photorealistic character design, AAA game asset concept art, hyper-detailed textures."
                    ),
                    "veo_cinematic_prompt": (
                        "Cinematic opening cutscene in 4k. The Master Alchemist adjusts their spectroscopy goggles with gloved hands inside a vast high-vaulted "
                        "laboratory filled with bubbling fractional distillation columns and glowing Schlenk lines. They carefully withdraw an amber ampoule "
                        "of sublimated philosophical sulfur, uncapping it with a hiss of escaping inert argon gas. Dramatic rim lighting, cinematic anamorphic lens flare."
                    )
                }
            ]
        }
        return manifest

    def save_prompts_manifest(self, output_path: str = "assets/ai_prompts_manifest.json") -> str:
        """Saves prompt manifest to disk for automated or manual generation."""
        os.makedirs(os.path.dirname(output_path), exist_ok=True)
        manifest = self.generate_character_asset_prompts()
        with open(output_path, "w", encoding="utf-8") as f:
            json.dump(manifest, f, indent=2)
        return output_path

if __name__ == "__main__":
    bridge = GoogleAIProBridge()
    print("=== Google AI Pro Services Bridge Status ===")
    status = bridge.get_status()
    print(json.dumps(status, indent=2))

    out_file = bridge.save_prompts_manifest()
    print(f"\nGenerated Asset Prompts Manifest saved to: {out_file}")
