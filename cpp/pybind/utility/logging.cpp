// ----------------------------------------------------------------------------
// -                        Open3D: www.open3d.org                            -
// ----------------------------------------------------------------------------
// Copyright (c) 2018-2024 www.open3d.org
// SPDX-License-Identifier: MIT
// ----------------------------------------------------------------------------

#include "open3d/utility/Logging.h"

#include "pybind/docstring.h"
#include "pybind/open3d_pybind.h"

#include <functional>
#include <memory>
#include <string>

namespace open3d {
namespace utility {

void pybind_logging_declarations(py::module& m) {
    py::native_enum<VerbosityLevel>(m, "VerbosityLevel", "enum.IntEnum",
                                    "Enum class for VerbosityLevel.")
            .value("Error", VerbosityLevel::Error)
            .value("Warning", VerbosityLevel::Warning)
            .value("Info", VerbosityLevel::Info)
            .value("Debug", VerbosityLevel::Debug)
            .export_values()
            .finalize();
    py::class_<VerbosityContextManager> verbosity_context_manager(
            m, "VerbosityContextManager",
            "A context manager to "
            "temporally change the "
            "verbosity level of Open3D");
}
void pybind_logging_definitions(py::module& m) {
    m.def("set_verbosity_level", &SetVerbosityLevel,
          "Set global verbosity level of Open3D", py::arg("verbosity_level"));
    docstring::FunctionDocInject(
            m, "set_verbosity_level",
            {{"verbosity_level",
              "Messages with equal or less than ``verbosity_level`` verbosity "
              "will be printed."}});

    m.def("get_verbosity_level", &GetVerbosityLevel,
          "Get global verbosity level of Open3D");
    docstring::FunctionDocInject(m, "get_verbosity_level");

    m.def("reset_print_function", []() {
        utility::LogInfo("Resetting default logger to print to terminal.");
        utility::Logger::GetInstance().ResetPrintFunction();
    });

    m.def("set_print_function",
      [](py::function py_print_fcn) {
          auto py_print_ptr = std::make_shared<py::function>(py_print_fcn);
          std::function<void(const std::string&)> print_wrapper =
              [py_print_ptr](const std::string& s) {
                  py::gil_scoped_acquire gil;
                  try {
                      (*py_print_ptr)(s);
                  } catch (const py::error_already_set& e) {
                      py::print("Open3D logger callback raised an exception:", e.what());
                  }
              };
          utility::Logger::GetInstance().SetPrintFunction(print_wrapper);
      },
      "Set a Python callable to receive Open3D console output. Callable receives a single string.");

      m.def("redirect_print_to_python_logger",
      [](const std::string& logger_name, const std::string& level = "info") {
          py::gil_scoped_acquire gil;
          py::module logging = py::module::import("logging");
          py::object pylogger = logging.attr("getLogger")(logger_name);
          auto pylogger_ptr = std::make_shared<py::object>(pylogger);
          std::function<void(const std::string&)> print_wrapper =
              [pylogger_ptr, level](const std::string& s) {
                  py::gil_scoped_acquire gil_inner;
                  try {
                      if (level == "debug") {
                          (*pylogger_ptr).attr("debug")(s);
                      } else if (level == "warning") {
                          (*pylogger_ptr).attr("warning")(s);
                      } else if (level == "error") {
                          (*pylogger_ptr).attr("error")(s);
                      } else {
                          (*pylogger_ptr).attr("info")(s);
                      }
                  } catch (const py::error_already_set& e) {
                      py::print("Open3D->logging callback error:", e.what());
                  }
              };
          utility::Logger::GetInstance().SetPrintFunction(print_wrapper);
      },
      "Redirect Open3D output to Python's logging.getLogger(name).\n"
      "Example: redirect_print_to_python_logger('open3d', level='info')");

    auto verbosity_context_manager =
            static_cast<py::class_<VerbosityContextManager>>(
                    m.attr("VerbosityContextManager"));
    verbosity_context_manager
            .def(py::init<VerbosityLevel>(),
                 "Create a VerbosityContextManager with a given VerbosityLevel",
                 "level"_a)
            .def(
                    "__enter__",
                    [&](VerbosityContextManager& cm) { cm.Enter(); },
                    "Enter the context manager")
            .def(
                    "__exit__",
                    [&](VerbosityContextManager& cm, pybind11::object exc_type,
                        pybind11::object exc_value,
                        pybind11::object traceback) { cm.Exit(); },
                    "Exit the context manager");
}

}  // namespace utility
}  // namespace open3d
