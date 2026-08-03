#define PY_SSIZE_T_CLEAN //similar to std::size_t , but is signed. This is needed for Py_ssize_t to be defined in Python.h (https://docs.python.org/3/c-api/intro.html#c-api-intro)
#include <Python.h>

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include <fstream>
#include <iomanip>

int main(int argc, char ** argv)
{
    const std::string pickle_path =
        argc > 1
            ? argv[1]
            : "data/MAST-U_like_active_coils.pickle";
    //maybe needs to be generalised further to work flawless with linux. 
    const char * virtual_env = std::getenv("VIRTUAL_ENV"); // Get the path to the virtual environment from the environment variable MacOS. where the python are installed. 

    if (virtual_env != nullptr)
    {
        const std::string python_path =
            std::string(virtual_env) +
            "/lib/python3.10/site-packages"; //need to have a numpy in this path. 

        setenv(
            "PYTHONPATH",
            python_path.c_str(),
            1
        );

        std::cout
            << "Using Python packages from: " //sanity check to check which python installation is being used.
            << python_path
            << '\n';
    }
    //automagically start the python interpreter.
    Py_Initialize();  

    if (!Py_IsInitialized())
    {
        std::cerr << "Failed to initialize Python.\n";
        return EXIT_FAILURE;
    }

    // Python equivalent:
    // import pickle
    //every python module/value is a PyObject
    PyObject * pickle_module =
        PyImport_ImportModule("pickle");

    if (pickle_module == nullptr) 
    {
        PyErr_Print();
        std::cerr << "Failed to import Python's pickle module.\n";
        Py_Finalize();
        return EXIT_FAILURE;
    }

    // Import Python's builtins module. needed to call open(). (again every python module/value is a PyObject)
    PyObject * builtins_module =
        PyImport_ImportModule("builtins");

    if (builtins_module == nullptr)
    {
        PyErr_Print();
        std::cerr << "Failed to import Python builtins.\n";
        Py_DECREF(pickle_module);
        Py_Finalize();
        return EXIT_FAILURE;
    }

    // Python equivalent:
    // open_function = builtins.open
    PyObject * open_function =
        PyObject_GetAttrString(
            builtins_module,
            "open"
        );

    if (open_function == nullptr)
    {
        PyErr_Print();
        std::cerr << "Failed to obtain Python open().\n";
        Py_DECREF(builtins_module);
        Py_DECREF(pickle_module);
        Py_Finalize();
        return EXIT_FAILURE;
    }

    // Python equivalent:
    // file_object = open(pickle_path, "rb")
    PyObject * file_object =
        PyObject_CallFunction(
            open_function,
            "ss",
            pickle_path.c_str(),
            "rb"
        );

    if (file_object == nullptr)
    {
        PyErr_Print();
        std::cerr
            << "Failed to open pickle file: "
            << pickle_path
            << '\n';

        Py_DECREF(open_function);
        Py_DECREF(builtins_module);
        Py_DECREF(pickle_module);
        Py_Finalize();

        return EXIT_FAILURE;
    }

    // Python equivalent:
    // load_function = pickle.load
    PyObject * load_function =
        PyObject_GetAttrString(
            pickle_module,
            "load"
        );

    if (load_function == nullptr)
    {
        PyErr_Print();
        std::cerr << "Failed to obtain pickle.load().\n";

        Py_DECREF(file_object);
        Py_DECREF(open_function);
        Py_DECREF(builtins_module);
        Py_DECREF(pickle_module);
        Py_Finalize();

        return EXIT_FAILURE;
    }

    // Python equivalent:
    // data = pickle.load(file_object)
    // deserialize the pickle file into a Python object (dictionary) so it can be accessed in C++. 
    PyObject * data =
        PyObject_CallFunctionObjArgs(
            load_function,
            file_object,
            nullptr
        );

    if (data == nullptr)
    {
        PyErr_Print();
        std::cerr << "Failed to deserialize pickle file.\n";

        Py_DECREF(load_function);
        Py_DECREF(file_object);
        Py_DECREF(open_function);
        Py_DECREF(builtins_module);
        Py_DECREF(pickle_module);
        Py_Finalize();

        return EXIT_FAILURE;
    }

    // Close the Python file.
    PyObject * close_result =
        PyObject_CallMethod(
            file_object,
            "close",
            nullptr
        );

    if (close_result == nullptr)
    {
        PyErr_Print();
        std::cerr << "Warning: failed to close Python file object.\n";
        PyErr_Clear();
    }
    else
    {
        Py_DECREF(close_result);
    }

    // Python equivalent:
    // python_values = data["PX"]["1"]["R"]
    PyObject * px =
        PyDict_GetItemString(data, "PX");

    PyObject * px1 =
        px != nullptr
            ? PyDict_GetItemString(px, "1")
            : nullptr;

    PyObject * python_values =
        px1 != nullptr
            ? PyDict_GetItemString(px1, "R")
            : nullptr;

    if (python_values == nullptr)
    {
        std::cerr
            << "Could not find data[\"PX\"][\"1\"][\"R\"].\n";

        Py_DECREF(data);
        Py_DECREF(load_function);
        Py_DECREF(file_object);
        Py_DECREF(open_function);
        Py_DECREF(builtins_module);
        Py_DECREF(pickle_module);
        Py_Finalize();

        return EXIT_FAILURE;
    }

    // Convert the Python list into a sequence that can be indexed efficiently.
    PyObject * sequence =
        PySequence_Fast(
            python_values,
            "Expected PX/1/R to be a Python sequence"
        );

    if (sequence == nullptr)
    {
        PyErr_Print();
        std::cerr << "PX/1/R is not a valid sequence.\n";

        Py_DECREF(data);
        Py_DECREF(load_function);
        Py_DECREF(file_object);
        Py_DECREF(open_function);
        Py_DECREF(builtins_module);
        Py_DECREF(pickle_module);
        Py_Finalize();

        return EXIT_FAILURE;
    }

    const Py_ssize_t count =
        PySequence_Fast_GET_SIZE(sequence);

    std::vector<double> r_values;
    r_values.reserve(
        static_cast<std::size_t>(count)
    );

    for (Py_ssize_t i = 0; i < count; ++i)
    {
        PyObject * item =
            PySequence_Fast_GET_ITEM(
                sequence,
                i
            );

        const double value =
            PyFloat_AsDouble(item);

        if (PyErr_Occurred())
        {
            PyErr_Print();

            std::cerr
                << "Element "
                << i
                << " could not be converted to double.\n";

            Py_DECREF(sequence);
            Py_DECREF(data);
            Py_DECREF(load_function);
            Py_DECREF(file_object);
            Py_DECREF(open_function);
            Py_DECREF(builtins_module);
            Py_DECREF(pickle_module);
            Py_Finalize();

            return EXIT_FAILURE;
        }

        r_values.push_back(value);
    }

    // the data is stored in a normal C++ vector.
    std::cout
        << "Loaded "
        << r_values.size()
        << " values from data[\"PX\"][\"1\"][\"R\"]\n\n";

    for (std::size_t i = 0; i < r_values.size(); ++i)
    {
        std::cout
            << "r_values["
            << i
            << "] = "
            << r_values[i]
            << '\n';
    }

    const std::string csv_filename = "r_values_from_pickle.csv";
    std::ofstream csv_file(csv_filename);
    csv_file << "R\n";

// Preserve/maintain a costant floating-point precision, to avoid nightmares with floating-point representation and precision loss when saving to CSV.
csv_file << std::setprecision(15);

for (double value : r_values)
{
    csv_file << value << '\n';
}

csv_file.close();

std::cout
    << "Saved "
    << r_values.size()
    << " values to "
    << csv_filename
    << '\n';
    //python reference cleanup. 
    //decreae the reference count of the sequence object to avoid memory leaks.
    Py_DECREF(sequence); 
    Py_DECREF(data); 
    Py_DECREF(load_function); 
    Py_DECREF(file_object);
    Py_DECREF(open_function);
    Py_DECREF(builtins_module);
    Py_DECREF(pickle_module);

    if (Py_FinalizeEx() < 0)
        return 120;

    return EXIT_SUCCESS;
}