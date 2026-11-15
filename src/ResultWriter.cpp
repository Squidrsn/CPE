#include "ResultWriter.h"
#include <fstream>
#include <stdexcept>

using namespace std;

void ResultWriter::writeResults(const string& file,
                                const vector<Result>& results) const {
    ofstream output(file);
    if (!output) {
        throw runtime_error("Cannot write " + file);
    }

    output << "airport,runway,status,reason,distance_m,time_s,"
           << "arrival_altitude_m,altitude_margin_m,runway_margin_m,"
           << "crosswind_mps,tailwind_mps,ground_speed_mps,available_distance_m,"
           << "margin_distance,margin_altitude,margin_runway,margin_obstacle,"
           << "margin_crosswind,margin_tailwind,margin_alignment,"
           << "approach_error_deg,bottleneck_score\n";

    for (const Result& result : results) {
        output << result.airport << ','
               << result.id << ','
               << result.status << ','
               << result.reason << ','
               << result.distance << ','
               << result.flightTime << ','
               << result.arrivalAltitude << ','
               << result.altitudeMargin << ','
               << result.runwayMargin << ','
               << result.crosswind << ','
               << result.tailwind << ','
               << result.groundSpeed << ','
               << result.availableDistance << ','
               << result.distanceScore << ','
               << result.altitudeScore << ','
               << result.runwayScore << ','
               << result.obstacleScore << ','
               << result.crosswindScore << ','
               << result.tailwindScore << ','
               << result.alignmentScore << ','
               << result.approachError << ','
               << result.bottleneckScore << '\n';
    }
}

void ResultWriter::writeTrajectory(const string& file,
                                   const Result& result) const {
    ofstream output(file);
    if (!output) {
        throw runtime_error("Cannot write " + file);
    }

    output << "time_s,x_m,y_m,altitude_m\n";
    for (const FlightPoint& point : result.path) {
        output << point.time << ','
               << point.x << ','
               << point.y << ','
               << point.altitude << '\n';
    }
}
