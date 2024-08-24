#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <cstdlib>
#include <unistd.h>
#include <stdexcept>
#include <termios.h>
#include <limits>
//#include "cppSocket.hpp"
constexpr int PORT = 8080; // Same port as defined in the server
