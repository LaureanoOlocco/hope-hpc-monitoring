/*
 * LuckyAlgorithmForSatellites - cannyEdgeFilter
 * Copyright (C) 2024, Operating Systems II.
 * Apr 24, 2024.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 */

#include "cannyEdgeFilter.hpp"
#include <iostream>
#include <fstream>
#include <vector>
#include <stdexcept>
//#include <zlib.h>

/*void compressImageAndSave(const std::vector<char>& data, const std::string& zipFilePath) {
    uLongf compressedSize = compressBound(data.size());
    std::vector<char> compressedData(compressedSize);

    if (compress((Bytef*)&compressedData[0], &compressedSize, (const Bytef*)&data[0], data.size()) != Z_OK) {
        throw std::runtime_error("Failed to compress image data");
    }

    compressedData.resize(compressedSize);

    // Guarda los datos comprimidos en un archivo .zip
    std::ofstream zipFile(zipFilePath, std::ios::binary);
    zipFile.write(&compressedData[0], compressedSize);
}*/

int main()
{

    std::cout << "\n==============================================================================" << std::endl;
    std::cout << "======================== Canny edge detection started ========================" << std::endl;
    std::cout << "==============================================================================" << std::endl;
    std::cout << "=========================== Processing first image ============================" << std::endl;
    std::cout << "==============================================================================" << std::endl;
   // EdgeDetection edgeDetection(40.0, 80.0, 1.0);
    //edgeDetection.cannyEdgeDetection("../img/20240415_161649_SN31_L3_SR_MS.tif", "output.jpg");
    std::cout << "==============================================================================" << std::endl;
    std::cout << "========================== Processing Second image ============================" << std::endl;
    std::cout << "==============================================================================" << std::endl;
    EdgeDetection edgeDetection2(40.0, 80.0, 1.0);
    edgeDetection2.cannyEdgeDetection("../img/Sentinel2_20230208T140711_10m.tif", "output2.jpg");
    std::cout << "==============================================================================" << std::endl;
    std::cout << "========================= Canny edge detection ended =========================" << std::endl;
    std::cout << "==============================================================================\n" << std::endl;

    return 0;
}
