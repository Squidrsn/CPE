#include "AircraftModel.h"
#include "EnvironmentModel.h"
#include "LandingEvaluator.h"
#include "AirportSelector.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace std;
void check(bool condition,const char* name) {
    if(!condition) throw runtime_error(name);
    cout<<"PASS: "<<name<<'\n';
}
int main() {
    try {
        Aircraft a;
        a.airspeed=60;
        a.glideRatio=12;
        a.landingSpeed=28;
        a.braking=3;
        AircraftModel model;
        check(abs(model.horizontalSpeed(a)-60*12/sqrt(145.0))<0.00001,"horizontal airspeed formula");
        check(abs(model.stoppingDistance(a)-784.0/6)<0.00001,"stopping distance formula");
        EnvironmentModel wind;
        Environment e;
        e.windSpeed=40;
        e.windFrom=90;
        check(abs(wind.windAlong(e,1,0)+40)<0.00001,"eastbound headwind");
        Scenario s;
        s.aircraft=a;
        s.aircraft.altitude=1200;
        Runway r;
        r.airport="Test";
        r.id="09";
        r.x=6000;
        r.y=0;
        r.length=900;
        LandingEvaluator eval;
        Result baseline=eval.evaluate(s,r, {
        }
        , {
        }
        );
        check(baseline.status=="FEASIBLE","baseline feasible");
        check(baseline.path.size()>10 && baseline.path[1].altitude<baseline.path[0].altitude,"time-dependent descent");
        r.open=false;
        check(eval.evaluate(s,r, {
        }
        , {
        }
        ).status=="NOT FEASIBLE","closed runway rejected");
        r.open=true;
        s.aircraft.altitude=100;
        check(eval.evaluate(s,r, {
        }
        , {
        }
        ).status=="NOT FEASIBLE","low altitude rejected");
        s.aircraft.altitude=1200;
        r.length=100;
        check(eval.evaluate(s,r, {
        }
        , {
        }
        ).status=="NOT FEASIBLE","short runway rejected");
        r.length=900;
        Obstacle obstacle;
        obstacle.x=3000;
        obstacle.y=0;
        obstacle.radius=300;
        obstacle.top=1150;
        check(eval.evaluate(s,r, {
            obstacle
        }
        , {
        }
        ).status=="NOT FEASIBLE","obstacle rejected");
        // Seven-margin regression: baseline values and bottleneck.
        s.aircraft.altitude = 1200;
        r.length = 900;
        r.open = true;
        Result seven = eval.evaluate(s, r, {}, {});
        check(seven.distanceScore > 0, "normalized distance margin");
        check(seven.altitudeScore > 0, "normalized altitude margin");
        check(seven.runwayScore > 0, "normalized runway margin");
        check(seven.obstacleScore == 1, "no hazard neutral margin");
        check(seven.crosswindScore >= 0, "normalized crosswind margin");
        check(seven.tailwindScore >= 0, "normalized tailwind margin");
        check(seven.alignmentScore >= 0, "normalized alignment margin");
        check(seven.bottleneckScore <= seven.distanceScore,
              "bottleneck is minimum margin");

        // A runway with small positive runway margin is marginal.
        r.length = model.stoppingDistance(a) + 150 + 5;
        Result marginal = eval.evaluate(s, r, {}, {});
        check(marginal.status == "MARGINAL", "marginal classification");
        r.length = 900;

        // Approach direction opposite runway heading is rejected.
        r.heading = 270;
        check(eval.evaluate(s, r, {}, {}).status == "NOT FEASIBLE",
              "approach alignment rejection");
        r.heading = 90;

        // Selection must maximize bottleneck, not altitude margin.
        Result choiceA = seven;
        Result choiceB = seven;
        choiceA.bottleneckScore = 0.2;
        choiceA.altitudeMargin = 900;
        choiceB.bottleneckScore = 0.4;
        choiceB.altitudeMargin = 100;
        AirportSelector selector;
        check(selector.bestIndex({choiceA, choiceB}) == 1,
              "bottleneck ranking");

        // A simultaneous wind and obstacle hazard must be rejected.
        s.weather.windSpeed = 25;
        s.weather.windFrom = 0;
        Obstacle hazard;
        hazard.x = 3000;
        hazard.y = 0;
        hazard.radius = 400;
        hazard.top = 1400;
        check(eval.evaluate(s, r, {hazard}, {}).status == "NOT FEASIBLE",
              "combined wind and obstacle hazard");
        cout << "All 20 checks passed.\n";
        return 0;
    }
    catch(const exception& e) {
        cerr<<"FAILED: "<<e.what()<<'\n';
        return 1;
    }
}
