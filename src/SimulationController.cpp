#include "SimulationController.h"
#include <fstream>

using namespace std;

vector<Result> SimulationController::run(
    const string& root,
    const string& scenarioFile,
    int& best) const {

    Scenario scenario = files.loadScenario(scenarioFile);
    vector<Runway> runways = files.loadRunways(root + "/data/runways.csv");
    vector<Obstacle> obstacles = files.loadObstacles(root + "/data/obstacles.csv");
    vector<Terrain> terrain = files.loadTerrain(root + "/data/terrain.csv");

    vector<Result> results;
    for (const Runway& runway : runways) {
        Result result = evaluator.evaluate(scenario, runway, obstacles, terrain);
        results.push_back(result);
    }

    best = selector.bestIndex(results);
    writer.writeResults(root + "/results/simulation_results.csv", results);

    if (best >= 0) {
        writer.writeTrajectory(root + "/results/trajectory.csv", results[best]);
    } else {
        // Clear the previous trajectory if no runway is feasible.
        ofstream output(root + "/results/trajectory.csv");
        output << "time_s,x_m,y_m,altitude_m\n";
    }

    return results;
}
