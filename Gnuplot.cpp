#include "include/Gnuplot.h"
#include <cstdio>
#include <iostream>
#include <sstream>

using namespace std;

Gnuplot::Gnuplot(const string& title_, const string& xlabel_ , const string& ylabel_ , 
                const vector<double >& xData_, const vector<vector<double >>& yData_,
                const vector<string>& seriesNames_): 
                title(title_), xlabel(xlabel_), ylabel(ylabel_), xData(xData_), yData(yData_), seriesNames(seriesNames_),
                gnuplotPipe(nullptr)
{
    gnuplotPipe = popen("gnuplot -persist", "w");

    if (!gnuplotPipe) 
    cout << " gnuplot not found..." << '\n';
}

Gnuplot::~Gnuplot()
{
    if (gnuplotPipe){
        fprintf(gnuplotPipe,"exit\n");
        pclose(gnuplotPipe);
        gnuplotPipe = nullptr;
    }
}

bool Gnuplot::plot(){
    if (xData.empty() || yData.empty() || yData.size() > 3){
        cout << "invalid input data" << endl;
        return false;
    }

    for (const vector<double>& series: yData){
        if (series.size() != xData.size()) {
            cout << "invalid input data" << endl;
                return false;
            }
        }
    if (!gnuplotPipe){
        cout << "gnuplot pipe not initialized" << endl;
        return false;
    }
    
    // temporal file
    vector<string> tempFile;
    tempFile.reserve(yData.size());

    for (size_t i = 0; i < yData.size(); ++i){
        tempFile.push_back("tempData" + to_string(i + 1) + ".dat");
        remove(tempFile.back().c_str());
    }

    // write data (x,y) into temp file
    for (size_t seriesIndex = 0; seriesIndex < yData.size(); ++seriesIndex) {
        FILE* tempDataFile = fopen(tempFile[seriesIndex].c_str(), "w");
        if (!tempDataFile) {
            for (const string& fileName : tempFile)
                remove(fileName.c_str());
            cout << "failed to create " << tempFile[seriesIndex] << '\n';
            return false;
        }
        // each row: t, value (converted to percentage)
        for (size_t i = 0; i < xData.size(); ++i)
            fprintf(tempDataFile, "%lf %lf\n", xData[i], yData[seriesIndex][i] * 100.0);
        fclose(tempDataFile);
    }
    
    // send gnuplot command
    fprintf(gnuplotPipe, "set terminal x11\n");
    fprintf(gnuplotPipe, "set grid\n");
    fprintf(gnuplotPipe, "set title '%s'\n", title.c_str());
    // label earning days
    fprintf(gnuplotPipe,
        "set arrow from 0,graph(0,0) to 0,graph(1,1) nohead lc rgb 'red'\n");
    fprintf(gnuplotPipe, "set format y '%%.2f%%%%'\n");
    fprintf(gnuplotPipe, "set xlabel '%s'\nset ylabel '%s (%%)'\n",
            xlabel.c_str(), ylabel.c_str());

    // high-contrast colors + thick lines
    fprintf(gnuplotPipe, "set linetype 1 lc rgb '#E63946' lw 3\n");
    fprintf(gnuplotPipe, "set linetype 2 lc rgb '#2A9D50' lw 3\n");
    fprintf(gnuplotPipe, "set linetype 3 lc rgb '#1D6FA4' lw 3\n");

    // legend: white background box, larger font
    fprintf(gnuplotPipe, "set key opaque box lc rgb '#AAAAAA'\n");
    fprintf(gnuplotPipe, "set key font ',12'\n");
    fprintf(gnuplotPipe, "set key spacing 1.4\n");

    // E[CAAR(t)] legend bottom-left, all others top-left
    if (title.find("CAAR(t)") != string::npos && title.find("Standard") == string::npos) {
        fprintf(gnuplotPipe, "set key left bottom\n");
    } else {
        fprintf(gnuplotPipe, "set key left top\n");
    }

    // seriesNames[i] show "Beat/Meet/Miss"
    ostringstream plotCommand;
    plotCommand << "plot ";
    for (size_t i = 0; i < tempFile.size(); ++i) {
        if (i > 0) plotCommand << ", ";
        string label = (i < seriesNames.size()) ? seriesNames[i]
                                                : ("Series " + to_string(i + 1));
        plotCommand << "\"" << tempFile[i] << "\""
                    << " with lines lt " << (i + 1) << " title '" << label << "'";
    }
    plotCommand << "\n";
    fprintf(gnuplotPipe, "%s", plotCommand.str().c_str());
    fflush(gnuplotPipe); // flush gnuplot

    cout << "press enter to continue...";
    cin.ignore();
    cin.get();

    for (const string& fileName : tempFile)
        remove(fileName.c_str());

    return true;
}
