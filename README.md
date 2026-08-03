#C++ Python Pickle Reader 

Standalone test embeding Python in a C++ program to load, read, extract a numeric array from a pickle file into a c++ vector<double> and write the values to a CSV.
Require cmake 13.8 or higher; minimum version that supports the "FindPython3" functionality. 
Usefull information (https://docs.python.org/3/c-api/intro.html#c-api-intro)


##Install 
## macOS 
###create a .venv with python 

/opt/homebrew/bin/python3.10 -m venv 
.venv source .venv/bin/activate

python -m pip install --upgrade pip
python -m pip install numpy

Pickle files contain NumPy objects, so it must be available to the embedded Python interpreter during deserialisation. 

### configure the project 

cmake -S . -B build \ -DPython3_EXECUTABLE="$VIRTUAL_ENV/bin/python"

###Build 
cmake --build build 

###Run 
 The PYTHONPATH setting allows the embedded python interpreter to find NumPy inside the .venv 

export PYTHONPATH="$VIRTUAL_ENV/lib/python3.10/site-packages" 
./build/read_pickle

##Linux (Ubuntu)
cd /path/to/pickle_read
rm -rf build
cmake -S . -B build \
  -DPython3_EXECUTABLE=/usr/bin/python3
cmake --build build
./build/read_pickle
