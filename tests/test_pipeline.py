import time
import os
import ts_engine

def test_pipeline():
    db_path = "test_metrics.db"
    if os.path.exists(db_path):
        os.remove(db_path)

    # Initialize Engine: 1,000,000 queue capacity, 1000ms tumbling window
    engine = ts_engine.Engine(db_path, 1000000, 1000)
    
    # Align start_time to 1000ms boundary to ensure exactly 100 windows
    start_time = int(time.time()) * 1000
    
    print("Ingesting 100,000 data points...")
    for i in range(100000):
        # Simulate 1000 data points per second (1ms apart)
        ts = start_time + i
        metric_id = i % 10 # 10 different metrics
        val = float(i)
        
        # If queue is full, this would return False and we could retry,
        # but our queue is huge (1M) so it won't fail here.
        engine.ingest(ts, metric_id, val)

    print("Shutting down engine to flush...")
    engine.shutdown()
    
    record_count = engine.get_db_record_count()
    print(f"Records in DB: {record_count}")
    
    # We generated 100,000 points over 100 seconds (100,000 ms).
    # With 1-second windows and 10 metrics, we expect 100 windows * 10 metrics = 1000 records
    assert record_count == 1000, f"Expected 1000 records, got {record_count}"
    
    print("Test passed!")
    
    if os.path.exists(db_path):
        os.remove(db_path)
