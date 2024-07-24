# Documentation

This project is an adaptation of Lab 1 corresponding to the course Operating Systems 2, which was written in C, to C++.
The documentation for that project can be found at the following repository: https://github.com/ICOMP-UNC/h-p-cpp-hope-programming-cpp-LaureanoOlocco

## Changes
Several changes have been made, detailed below:
- Addition of a new module called Satellite image contouring system: This module allows clients to upload and download satellite images to the server using sockets This module provides a Canny Edge filter so that clients have the option of requesting that the image to be downloaded is first passed through the filter.
- Saving shelter information (which was previously stored in the refuge.json file) using RocksDB: This involves using GET when clients want to obtain updated shelter information and POST when a client wants to update supply information or when the possible_infection module wants to update the number of infected people.

## Diagram

The new arquitecture diagram for the proyect is as follows: 

See Arquitecture.excalidraw

