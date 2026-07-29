# High-Throughput Time-Series Engine (`ts_engine`)

A hyper-fast telemetry ingestion and aggregation engine built in **modern C++20**, backed by **SQLite**, and easily accessible via **Python**.

---

## Architecture Overview

```
 ┌─────────────────────────────────────────────────────────────┐
 │                      Python Client                          │
 │      (Ingests 100,000+ telemetry data points/sec)           │
 └──────────────────────────────┬──────────────────────────────┘
                                │ PyBind11 C++ API
 ┌──────────────────────────────▼──────────────────────────────┐
 │                     ts_engine::Engine                       │
 ├──────────────────────────────┬──────────────────────────────┤
 │  Lock-Free Ingestion         │  Tumbling Window Aggregation │
 │  - SPSC Ring Buffer          │  - std::jthread background   │
 │  - Atomic operations         │  - Min/Max/Sum/Count         │
 ├──────────────────────────────┴──────────────┬───────────────┤
 │                                             │               │
 │               StorageDB (SQLite)            │               │
 │               - WAL Mode for fast writes    │               │
 │               - Batch Transaction Inserts   │               │
 │                                             │               │
 └─────────────────────────────────────────────┴───────────────┘
```

---

## Features

- **Lock-Free Concurrency**: Uses an atomic SPSC (Single Producer Single Consumer) Ring Buffer to ensure python threads never block during telemetry ingestion.
- **Tumbling Window Aggregation**: A dedicated C++ `std::jthread` silently consumes the lock-free queue, aggregating high-frequency points into optimized time windows (e.g. 1 second blocks).
- **SQLite Persistence**: Automatically flushes aggregated tumbling windows in batched SQL transactions, keeping database size tiny and query performance lightning fast.
- **Zero-Friction Python**: Wrapped with `pybind11` and packaged with `scikit-build-core`.

---

## Quick Start

### Installation

```bash
git clone https://github.com/RhysticPatrol/ts_engine.git
cd ts_engine

python3 -m venv .venv
source .venv/bin/activate

# Install dependencies and build the C++ extension wheel
pip install scikit-build-core pybind11 numpy pytest
pip install .
```

### Usage Example

```python
import time
import ts_engine

# 1. Initialize Engine
#    - SQLite file: "telemetry.db"
#    - Lock-free queue capacity: 1,000,000 items
#    - Aggregation Window: 1000ms (1 second)
engine = ts_engine.Engine("telemetry.db", 1000000, 1000)

print("Ingesting raw metrics at maximum speed...")
current_time_ms = int(time.time() * 1000)

for i in range(500000):
    metric_id = i % 5  # e.g., CPU, RAM, Disk, Network, Temp
    value = 50.0 + (i % 10)
    
    # Engine immediately pushes this to the C++ lock-free queue and returns
    engine.ingest(current_time_ms + i, metric_id, value)

# 2. Graceful Shutdown
#    - Safely drains the queue and flushes the final window to SQLite
engine.shutdown()

print(f"Aggregated windows stored in database: {engine.get_db_record_count()}")
```

---

## Testing

Run the included `pytest` suite to validate high-throughput ingestion:

```bash
pytest tests/
```

---

## License

MIT License
