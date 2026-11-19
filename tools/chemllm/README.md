# ChemLLM-7B Integration — Athanor Ascension: Labcraft

This directory provides the local LLM bridge connecting Ollama's ChemLLM-7B to Unreal Engine 5.4's thermodynamic and spectroscopy simulation.

## Components

- **`system_prompt_chemllm.md`**: Authoritative system prompt enforcing pure JSON output, valency conservation, and analytical peak prediction.
- **`Modelfile`**: Ready-to-use Ollama Modelfile with deterministic temperature ($T = 0.05$) and stop tokens.
- **`chemllm_bridge.py`**: Python REST client connecting to `http://localhost:11434` with automatic model tag resolution (`hf.co/ceafgnigguh123/ChemLLM-7B-Chat-GGUF:Q4_K_M`) and graceful physical fallbacks.
- **`test_chemllm_bridge.py`**: Automated test suite verifying schema adherence and offline fallback.

## Quickstart

1. **Verify Ollama is Running**:
   ```bash
   ollama list
   ```

2. **Run Bridge Smoke Check**:
   ```bash
   python tools/chemllm/chemllm_bridge.py
   ```

3. **Run Automated Tests**:
   ```bash
   python -I tools/chemllm/test_chemllm_bridge.py
   ```
