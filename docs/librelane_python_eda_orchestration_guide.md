https://librelane.readthedocs.io/en/stable/
# How LibreLane Orchestrates an EDA Tool Flow in Python

Building an Electronic Design Automation (EDA) flow from scratch is notoriously difficult when you rely purely on shell scripts or ad-hoc Tcl files. Tools crash, file paths get overwritten, designs become non-reproducible, and passing data between heterogeneous binaries (Yosys, OpenROAD, Magic, KLayout, Netgen) quickly becomes brittle.

**LibreLane** (formerly OpenLane 2.0) solves this by treating an ASIC implementation flow as a **typed, functional, immutable state-machine pipeline in Python**.

This guide breaks down LibreLane's architecture so you can understand how it works and replicate its design patterns to build your own EDA orchestrator from scratch.

---

## 1. The Four Core Submodules

LibreLane is structured around four cleanly separated Python submodules:

| Submodule | Responsibility |
| :--- | :--- |
| `librelane.config` | Parses, type-checks, resolves paths, and locks down design & PDK configuration into an **immutable** object. |
| `librelane.state` | Represents an **immutable snapshot** of all design artifacts (Netlist, DEF, GDS, SDF, etc.) and design **metrics** at a single point in time. |
| `librelane.steps` | The atomic execution unit. Wraps an external EDA binary (or pure Python logic) as a pure function: `(Config, State) -> State`. |
| `librelane.flows` | Composes and schedules `Step` instances—sequentially, conditionally, or in parallel—to achieve a full RTL-to-GDSII flow. |

---

## 2. The Functional Core Principle

Every design decision in LibreLane stems from one mathematical invariant:

$$\text{State}_{i} = \text{Step}_{i}(\text{State}_{i-1}, \text{Config})$$

To guarantee **hermeticity** and **reproducibility**, LibreLane enforces strict rules on every `Step`:
1. **No in-place modification:** A step never overwrites files from an earlier step. It writes new files exclusively to its own dedicated directory (`self.step_dir`).
2. **Immutable Config:** A step cannot mutate `config_in` at runtime.
3. **Closed World (Hermeticity):** A step can only read files explicitly passed in via `Config` or `State`. External filesystem paths effectively do not exist.
4. **Fixed Seeds:** Random number generator (PRNG) seeds are explicitly configured and passed to underlying tools.

---

## 3. Deep Dive: How Each Component Works

### A. Configuration (`config`)
Instead of passing untyped strings around, each `Step` declares its own `config_vars` using strongly typed descriptors (supporting `str`, `int`, `bool`, `Decimal` instead of `float` for precision, `Path`, `Enum`, `List`, and `Dict`).

- A `Flow`'s configuration schema is simply the **union** of all `config_vars` declared by its steps.
- A **Configuration Builder** reads raw input (JSON, YAML, Tcl, or Python `dict`), validates types, resolves relative paths, checks PDK compatibility, and compiles an immutable `Config` object before any tool runs.

### B. State (`state`)
A `State` object has two main parts:
1. **Views (Files):** A dictionary mapping a `DesignFormat` enum (e.g., `NETLIST`, `DEF`, `GDS`, `SPEF`) to a file `Path` (or nested dictionary of paths for multi-corner STA).
2. **Metrics:** A JSON-serializable dictionary tracking numbers like cell count, wirelength, die area, worst negative slack (WNS), DRC violations, etc.

Each `Step` explicitly declares:
- `inputs`: Which `DesignFormat` keys *must* exist in `state_in` before the step runs.
- `outputs`: Which `DesignFormat` keys the step is *allowed* to update in `state_out`.

If a step fails to provide a required input or tries to modify an undeclared output, the infrastructure raises an exception immediately.

### C. Steps (`steps`) & Wrapping External EDA Tools
Most EDA tools are C/C++ binaries driven by Tcl, Python, or CLI flags. LibreLane uses an Object-Oriented hierarchy to avoid boilerplate:

```text
Step (Abstract Base Class)
 ├── Generic Python Step
 └── TclStep (Subprocess + Env Var Marshaling + Reproducible Generation)
      ├── YosysStep
      ├── OpenROADStep
      ├── MagicStep
      └── KLayoutStep
```

#### The `start()` vs `run()` Pattern
- **`start()` (`@final`):** Users and flows **only** call `step.start()`. It handles logging, creating `self.step_dir`, validating `inputs` in `state_in`, calling `run()`, validating `outputs`, and returning the new immutable `State`.
- **`run()` (`@protected`):** Subclasses override this method to invoke the actual tool and return `(views_update, metrics_update)`.

#### How `TclStep` Bridges Python to EDA Binaries
When `TclStep` runs a subprocess (e.g., `openroad` or `yosys`):
1. **Config Marshaling:** Every configuration variable is exported as an environment variable (`List` $\rightarrow$ space-joined string, `bool` $\rightarrow$ `"1"`/`"0"`, `Enum` $\rightarrow$ name, `Decimal`/`int` $\rightarrow$ base-10 string).
2. **State Marshaling:**
   - Input views are exposed as `CURRENT_<FORMAT>` (e.g., `CURRENT_DEF=/path/to/prev/design.def`).
   - Output targets are exposed as `SAVE_<FORMAT>` (e.g., `SAVE_DEF=/path/to/step_dir/design.def`).
3. **Metric Extraction:** Stdout/stderr from the subprocess is parsed automatically for special markers like `%OL_METRIC` so tool metrics flow straight back into Python's `State.metrics`.
4. **Reproducible Bundles:** If a subprocess fails, `TclStep` packages the exact inputs, scripts, and environment variables into a standalone **reproducible** directory so you can debug the EDA tool in isolation without rerunning the entire flow.

### D. Flows (`flows`) & Orchestration
A `Flow` connects steps together. LibreLane supports two main styles:

1. **`SequentialFlow` (e.g., the built-in `Classic` flow):**
   Runs a declared list of steps in order, piping `state_out` of step $i-1$ into `state_in` of step $i$:
   - Supports **step substitution** (e.g., replacing `Magic.DRC` with `KLayout.DRC` in config).
   - Supports **step insertion** (`-StepID` to insert before, `+StepID` to insert after).
2. **Custom Flows (Branching, Loops, & Parallelism):**
   By overriding `Flow.run()`, you can write arbitrary Python logic:
   - Run multiple synthesis strategies in parallel using `self.start_step_async()`, which returns a `Future[State]`.
   - Inspect `future.result().metrics` (e.g., area or timing) and pick the winning branch to send into floorplanning/placement.
   - Catch `StepError` and retry with different parameters (e.g., lowering core utilization if placement fails).
   - Distinguish fatal `StepError` from `DeferredStepError` (e.g., timing or DRC violations that shouldn't halt the flow until the final report).

---

## 4. Minimal Blueprint: Build Your Own EDA Orchestrator

Here is a minimal, self-contained Python skeleton demonstrating LibreLane's core architecture. You can extend this with real `subprocess.run()` calls to Yosys, OpenROAD, Magic, etc.

```python
from __future__ import annotations
from abc import ABC, abstractmethod
from dataclasses import dataclass, field
from enum import Enum
from pathlib import Path
from types import MappingProxyType
from typing import Dict, List, Mapping, Tuple, Type
import os
import subprocess


class DesignFormat(Enum):
    VERILOG = "nl"
    DEF = "def"
    GDS = "gds"


@dataclass(frozen=True)
class State:
    """Immutable snapshot of design views and metrics."""
    views: Mapping[DesignFormat, Path] = field(default_factory=dict)
    metrics: Mapping[str, float | int | str] = field(default_factory=dict)

    def evolve(
        self,
        views_update: Dict[DesignFormat, Path] | None = None,
        metrics_update: Dict[str, float | int | str] | None = None,
    ) -> State:
        new_views = dict(self.views)
        if views_update:
            new_views.update(views_update)
        new_metrics = dict(self.metrics)
        if metrics_update:
            new_metrics.update(metrics_update)
        return State(
            views=MappingProxyType(new_views),
            metrics=MappingProxyType(new_metrics),
        )


class Step(ABC):
    id: str
    inputs: List[DesignFormat] = []
    outputs: List[DesignFormat] = []

    def __init__(self, config: Mapping[str, str], state_in: State, run_dir: Path):
        self.config = MappingProxyType(dict(config))
        self.state_in = state_in
        self.step_dir = run_dir / self.id
        self.step_dir.mkdir(parents=True, exist_ok=True)
        self.state_out: State | None = None

    def start(self) -> State:
        """Final wrapper: validates inputs, executes run(), validates outputs."""
        for fmt in self.inputs:
            if fmt not in self.state_in.views:
                raise RuntimeError(f"[{self.id}] Missing required input: {fmt.name}")

        views_update, metrics_update = self.run()

        for fmt in views_update:
            if fmt not in self.outputs:
                raise RuntimeError(f"[{self.id}] Undeclared output: {fmt.name}")

        self.state_out = self.state_in.evolve(views_update, metrics_update)
        return self.state_out

    @abstractmethod
    def run(self) -> Tuple[Dict[DesignFormat, Path], Dict[str, float | int | str]]:
        """Subclasses implement actual tool invocation here."""
        ...


class TclStep(Step, ABC):
    """Bridges Python Config/State to a Tcl-based EDA subprocess."""

    @abstractmethod
    def get_command(self) -> List[str]:
        ...

    def run(self) -> Tuple[Dict[DesignFormat, Path], Dict[str, float | int | str]]:
        env = os.environ.copy()

        # 1. Marshal Config -> Env Vars
        for k, v in self.config.items():
            env[k] = str(v)

        # 2. Marshal Input Views -> CURRENT_<FORMAT>
        for fmt in self.inputs:
            env[f"CURRENT_{fmt.name}"] = str(self.state_in.views[fmt])

        # 3. Marshal Output Paths -> SAVE_<FORMAT>
        planned_outputs: Dict[DesignFormat, Path] = {}
        for fmt in self.outputs:
            out_path = self.step_dir / f"design.{fmt.value}"
            planned_outputs[fmt] = out_path
            env[f"SAVE_{fmt.name}"] = str(out_path)

        # 4. Run Subprocess & Parse Metrics
        proc = subprocess.run(
            self.get_command(),
            env=env,
            cwd=self.step_dir,
            capture_output=True,
            text=True,
            check=True,
        )

        metrics: Dict[str, float | int | str] = {}
        for line in proc.stdout.splitlines():
            if line.startswith("%METRIC "):
                _, key, val = line.split(" ", 2)
                metrics[key] = val

        return planned_outputs, metrics


class SequentialFlow:
    steps: List[Type[Step]] = []

    def __init__(self, config: Dict[str, str], run_dir: Path):
        self.config = config
        self.run_dir = run_dir

    def run(self, initial_state: State) -> Tuple[State, List[Step]]:
        state = initial_state
        executed: List[Step] = []
        for idx, step_cls in enumerate(self.steps):
            step = step_cls(self.config, state, self.run_dir / f"{idx:02d}-{step_cls.id}")
            state = step.start()
            executed.append(step)
        return state, executed
```

---

## 5. Key Takeaways for Building Your Own EDA Tool Flow
1. **Separate orchestration from execution:** Use Python for control flow, validation, caching, parallelism, and metric comparison. Let C/C++ tools do the heavy lifting via subprocesses.
2. **Make `State` and `Config` immutable:** This enables trivial rewinding, design-space exploration (trying 5 configs from the same synthesis state), and parallel branching without race conditions.
3. **Treat every step directory as isolated:** It makes debugging, logging, and generating bug-report reproducibles almost effortless.
4. **Standardize tool I/O via environment variables:** `CURRENT_*` / `SAVE_*` conventions let you swap or add EDA tools without rewriting the flow engine.


