#include "icarus/scenario.hpp"
#include "icarus/simulation.hpp"
#include "icarus/report.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

int main(){
    int failures=0;auto check=[&](bool ok,const char* message){if(!ok){++failures;std::cerr<<"FAIL: "<<message<<'\n';}};
    const auto scenario=icarus::load_scenario(ICARUS_NETWORK_TEST_DATA_DIR);
    check(scenario.od_demands.size()==5,"loads five OD pairs");
    icarus::SimulationConfig cfg;cfg.steps=4;cfg.start_hour=6;
    const auto results=icarus::simulate(scenario,cfg);
    check(results.at(0).od_assignment_enabled,"OD mode enabled");
    check(results.at(0).roads.at(2).demand_vehicles>0,"direct route is used before closure");
    check(results.at(0).unserved_od_trips==0,"all trips served before closure");
    check(results.at(2).roads.at(2).closed,"direct link closes at scheduled step");
    check(results.at(2).roads.at(2).demand_vehicles==0,"closed link carries no trips");
    check(results.at(2).roads.at(0).demand_vehicles>results.at(0).roads.at(0).demand_vehicles,"flow shifts onto alternate first link");
    check(results.at(2).roads.at(1).demand_vehicles>results.at(0).roads.at(1).demand_vehicles,"flow shifts onto alternate second link");
    check(results.at(2).unserved_od_trips==0,"alternate path serves affected trips");
    check(results.at(2).total_link_volume_vehicles>results.at(2).total_od_trips,"link volume counts each link traversed");
    auto isolated=scenario;
    isolated.disruptions.push_back({"CLOSE_AB","R_AB",0,1,0.0,"test"});
    isolated.disruptions.push_back({"CLOSE_AC","R_AC",0,1,0.0,"test"});
    isolated.disruptions.push_back({"CLOSE_AD","R_AD",0,1,0.0,"test"});
    cfg.steps=1;cfg.start_hour=6;const auto blocked=icarus::simulate(isolated,cfg).front();
    check(blocked.unreachable_od_pairs==3,"three OD pairs become unreachable");
    check(blocked.unserved_od_trips>0,"unreachable trips counted as unserved");
    check(blocked.unserved_demand_share>0&&blocked.unserved_demand_share<1,"unserved share is a fraction");
    const auto json=icarus::to_json(scenario,results);
    check(json.find("\"od_assignment_enabled\": true")!=std::string::npos,"JSON reports OD mode");
    check(json.find("\"unreachable_od_pairs\"")!=std::string::npos,"JSON reports unreachable OD count");
    check(json.find("\"turn_restrictions_enabled\": false")!=std::string::npos,"JSON records disabled turn restrictions");
    check(json.find("\"total_turn_delay_vehicle_minutes\"")!=std::string::npos,"JSON reports total turn delay");
    auto turnScenario=scenario;
    const auto roadAB=*std::find_if(scenario.roads.begin(),scenario.roads.end(),[](const auto& r){return r.id=="R_AB";});
    const auto roadBC=*std::find_if(scenario.roads.begin(),scenario.roads.end(),[](const auto& r){return r.id=="R_BC";});
    turnScenario.roads={roadAB,roadBC};
    turnScenario.disruptions.clear();
    turnScenario.od_demands={{"OD_TURN","A","C",100.0}};
    turnScenario.turn_restrictions={{"TURN_AB_BC","R_AB","R_BC",2.0,false}};
    const auto penalized=icarus::simulate(turnScenario,cfg).front();
    check(std::abs(penalized.roads.at(0).demand_vehicles-95.0)<1e-6,"turn penalty scenario assigns flow to first road");
    check(std::abs(penalized.roads.at(1).demand_vehicles-95.0)<1e-6,"turn penalty scenario assigns flow to second road");
    check(std::abs(penalized.total_turn_delay_vehicle_minutes-190.0)<1e-6,"turn delay is demand weighted");
    check(penalized.demand_weighted_travel_time_minutes>20.0&&penalized.demand_weighted_travel_time_minutes<20.1,"demand-weighted travel time includes the turn penalty");
    turnScenario.turn_restrictions={{"TURN_AB_BC","R_AB","R_BC",0.0,true}};
    const auto prohibited=icarus::simulate(turnScenario,cfg).front();
    check(prohibited.unreachable_od_pairs==1,"prohibited turn makes the only route unreachable");
    check(std::abs(prohibited.unserved_od_trips-95.0)<1e-6,"prohibited turn demand is counted as unserved");
    check(prohibited.total_turn_delay_vehicle_minutes==0.0,"prohibited turn does not add a delay");
    const auto temp=std::filesystem::temp_directory_path()/"icarus-bad-od-test";
    std::filesystem::remove_all(temp);std::filesystem::copy(std::filesystem::path(ICARUS_NETWORK_TEST_DATA_DIR),temp,std::filesystem::copy_options::recursive);
    {std::ofstream f(temp/"od_demand.csv",std::ios::trunc);f<<"id,origin_zone,destination_zone,trips_per_hour\nOD_BAD,A,UNKNOWN,10\n";}
    bool rejected=false;try{(void)icarus::load_scenario(temp);}catch(const std::runtime_error&){rejected=true;}
    check(rejected,"OD references to unknown zones are rejected");
    {std::ofstream f(temp/"od_demand.csv",std::ios::trunc);f<<"id,origin_zone,destination_zone,trips_per_hour\n";}
    {std::ofstream f(temp/"turn_restrictions.csv",std::ios::trunc);f<<"id,from_road_id,to_road_id,penalty_minutes,prohibited\nTURN_BAD,R_AB,R_DC,0,false\n";}
    bool rejectedTurn=false;try{(void)icarus::load_scenario(temp);}catch(const std::runtime_error&){rejectedTurn=true;}
    check(rejectedTurn,"turn restrictions joining non-adjacent roads are rejected");
    std::filesystem::remove_all(temp);
    if(failures) return 1;std::cout<<"All ICARUS OD and turn-restriction tests passed.\n";return 0;
}
