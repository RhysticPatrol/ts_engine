#include <pybind11/pybind11.h>
#include "../cpp/engine.hpp"

namespace py = pybind11;

PYBIND11_MODULE(ts_engine, m) {
    m.doc() = "High-Throughput Time-Series Engine";

    py::class_<ts_engine::Engine>(m, "Engine")
        .def(py::init<const std::string&, size_t, uint64_t>(),
             py::arg("db_path"), py::arg("queue_capacity") = 1000000, py::arg("window_size_ms") = 1000)
        .def("ingest", &ts_engine::Engine::ingest,
             py::arg("timestamp_ms"), py::arg("metric_id"), py::arg("value"))
        .def("shutdown", &ts_engine::Engine::shutdown)
        .def("get_db_record_count", &ts_engine::Engine::get_db_record_count);
}
