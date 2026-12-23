#include "icarus/simulation.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

namespace icarus { namespace {
constexpr double eps=1e-9; constexpr std::size_t iterations=12;
struct TurnRule { double penalty_minutes=0.0; bool prohibited=false; };
using TurnMap = std::vector<std::unordered_map<std::size_t,TurnRule>>;
struct PathResult { std::vector<std::size_t> edges; double turn_delay_minutes=0.0; };
void validate(const Scenario& s){
    std::unordered_set<std::string> zones,roads,events,ods,turnIds;
    std::unordered_map<std::string,const Road*> roadsById;
    std::unordered_map<std::string,std::unordered_set<std::string>> turnPairs;
    long long pop=0;
    for(const auto& z:s.zones){
        if(z.id.empty()||z.name.empty()||!zones.insert(z.id).second||z.population<0||z.population>1000000000LL||
           z.service_capacity<0||z.service_capacity>1000000000LL||!std::isfinite(z.baseline_risk)||z.baseline_risk<0||z.baseline_risk>1)
            throw std::invalid_argument("invalid zone in scenario");
        if(pop>std::numeric_limits<long long>::max()-z.population)throw std::invalid_argument("population overflow");
        pop+=z.population;
    }
    for(const auto& r:s.roads){
        if(r.id.empty()||!roads.insert(r.id).second||!zones.count(r.from_zone)||!zones.count(r.to_zone)||r.from_zone==r.to_zone||
           !std::isfinite(r.capacity_vehicles)||r.capacity_vehicles<=0||r.capacity_vehicles>1e9||
           !std::isfinite(r.free_flow_minutes)||r.free_flow_minutes<=0||r.free_flow_minutes>1e6||
           !std::isfinite(r.baseline_demand)||r.baseline_demand<0||r.baseline_demand>1e9)
            throw std::invalid_argument("invalid road in scenario");
        roadsById.emplace(r.id,&r);
    }
    for(const auto& e:s.disruptions){
        if(e.id.empty()||!events.insert(e.id).second||!roads.count(e.road_id)||e.end_step<=e.start_step||
           !std::isfinite(e.capacity_factor)||e.capacity_factor<0||e.capacity_factor>1)
            throw std::invalid_argument("invalid disruption in scenario");
    }
    for(const auto& t:s.turn_restrictions){
        const auto from=roadsById.find(t.from_road_id),to=roadsById.find(t.to_road_id);
        if(t.id.empty()||!turnIds.insert(t.id).second||from==roadsById.end()||to==roadsById.end()||
           from->second->to_zone!=to->second->from_zone||!std::isfinite(t.penalty_minutes)||
           t.penalty_minutes<0||t.penalty_minutes>1e6||(t.prohibited&&t.penalty_minutes!=0.0)||
           !turnPairs[t.from_road_id].insert(t.to_road_id).second)
            throw std::invalid_argument("invalid turn restriction in scenario");
    }
    if(s.turn_restrictions.size()>50000)throw std::invalid_argument("at most 50,000 turn restrictions are supported");
    if(s.od_demands.size()>10000)throw std::invalid_argument("at most 10,000 OD demand rows are supported");
    for(const auto& d:s.od_demands){
        if(d.id.empty()||!ods.insert(d.id).second||!zones.count(d.origin_zone)||!zones.count(d.destination_zone)||
           d.origin_zone==d.destination_zone||!std::isfinite(d.trips_per_hour)||d.trips_per_hour<0||d.trips_per_hour>1e9)
            throw std::invalid_argument("invalid origin-destination demand");
    }
    for(double m:s.hourly_demand_multipliers)if(!std::isfinite(m)||m<0||m>10)throw std::invalid_argument("invalid hourly demand multiplier");
}
double travel_cost(const Road& r,double flow,double capacity){
    const double u=capacity<=eps?0:std::min(flow/capacity,10.0), u2=u*u;
    return r.free_flow_minutes*(1.0+0.15*u2*u2);
}
PathResult path_for(std::size_t origin,std::size_t dest,const Scenario& s,
 const std::vector<std::vector<std::size_t>>& adjacency,const std::vector<double>& flows,
 const std::vector<double>& caps,const std::vector<std::size_t>& to,const TurnMap& turns){
    const double inf=std::numeric_limits<double>::infinity();
    std::vector<double> dist(s.roads.size(),inf);
    std::vector<std::size_t> prev(s.roads.size(),s.roads.size());
    using Item=std::pair<double,std::size_t>;
    std::priority_queue<Item,std::vector<Item>,std::greater<Item>> q;
    for(const auto edge:adjacency[origin]){
        if(caps[edge]<=eps)continue;
        const double candidate=travel_cost(s.roads[edge],flows[edge],caps[edge]);
        if(candidate+eps<dist[edge]){dist[edge]=candidate;q.push({candidate,edge});}
    }
    std::size_t terminal=s.roads.size();
    while(!q.empty()){
        const auto [distance,edge]=q.top();q.pop();
        if(distance>dist[edge]+eps)continue;
        if(to[edge]==dest){terminal=edge;break;}
        for(const auto next:adjacency[to[edge]]){
            if(caps[next]<=eps)continue;
            const auto rule=turns[edge].find(next);
            if(rule!=turns[edge].end()&&rule->second.prohibited)continue;
            const double penalty=rule==turns[edge].end()?0.0:rule->second.penalty_minutes;
            const double candidate=distance+penalty+travel_cost(s.roads[next],flows[next],caps[next]);
            if(candidate+eps<dist[next]){dist[next]=candidate;prev[next]=edge;q.push({candidate,next});}
        }
    }
    PathResult result;
    if(terminal>=s.roads.size())return result;
    for(auto edge=terminal;;edge=prev[edge]){
        result.edges.push_back(edge);
        if(prev[edge]>=s.roads.size())break;
    }
    std::reverse(result.edges.begin(),result.edges.end());
    for(std::size_t i=1;i<result.edges.size();++i){
        const auto rule=turns[result.edges[i-1]].find(result.edges[i]);
        if(rule!=turns[result.edges[i-1]].end())result.turn_delay_minutes+=rule->second.penalty_minutes;
    }
    return result;
}
}
std::vector<StepMetrics> simulate(const Scenario& s,const SimulationConfig& c){
    if(c.steps==0||c.steps>10000)throw std::invalid_argument("steps must be 1..10000");
    if(c.start_hour<0||c.start_hour>23)throw std::invalid_argument("start_hour must be 0..23");
    if(s.zones.empty()||s.roads.empty())throw std::invalid_argument("scenario requires at least one zone and one road");
    validate(s);
    std::unordered_map<std::string,std::size_t> zi,ri;
    for(std::size_t i=0;i<s.zones.size();++i)zi.emplace(s.zones[i].id,i);
    std::vector<std::size_t> from,to; from.reserve(s.roads.size());to.reserve(s.roads.size());
    std::vector<std::vector<std::size_t>> adjacency(s.zones.size());
    for(std::size_t i=0;i<s.roads.size();++i){ri.emplace(s.roads[i].id,i);from.push_back(zi.at(s.roads[i].from_zone));to.push_back(zi.at(s.roads[i].to_zone));adjacency[from.back()].push_back(i);}
    TurnMap turnRules(s.roads.size());
    for(const auto& rule:s.turn_restrictions){
        turnRules[ri.at(rule.from_road_id)].emplace(ri.at(rule.to_road_id),TurnRule{rule.penalty_minutes,rule.prohibited});
    }
    long long population=0; long double covered=0,riskCovered=0,riskPop=0,nominalCapacity=0;
    for(const auto& z:s.zones){population+=z.population;const auto n=std::min(z.population,z.service_capacity);
        const long double w=static_cast<long double>(z.population)*(1.0L+z.baseline_risk);covered+=n;
        riskCovered+=w*(z.population==0?1.0L:static_cast<long double>(n)/z.population);riskPop+=w;}
    for(const auto& r:s.roads)nominalCapacity+=r.capacity_vehicles;
    const double coverage=population==0?1.0:static_cast<double>(covered/population);
    const double riskCoverage=riskPop<=0?1.0:static_cast<double>(riskCovered/riskPop);
    const bool odMode=!s.od_demands.empty(); std::vector<StepMetrics> results;results.reserve(c.steps);
    for(std::size_t step=0;step<c.steps;++step){
        StepMetrics m;m.step=step;m.hour=(c.start_hour+static_cast<int>(step%24))%24;m.population=population;
        m.service_coverage=coverage;m.risk_weighted_service_coverage=riskCoverage;m.od_assignment_enabled=odMode;
        std::vector<double> factors(s.roads.size(),1.0);
        for(const auto& e:s.disruptions)if(step>=e.start_step&&step<e.end_step)factors[ri.at(e.road_id)]*=e.capacity_factor;
        std::vector<double> caps(s.roads.size());for(std::size_t i=0;i<caps.size();++i)caps[i]=s.roads[i].capacity_vehicles*factors[i];
        std::vector<double> flows(s.roads.size(),0.0);long double totalDemand=0,unserved=0;
        double turnDelayVehicleMinutes=0.0;
        if(odMode){
            std::vector<double> tripCounts;tripCounts.reserve(s.od_demands.size());
            for(const auto& od:s.od_demands){double trips=od.trips_per_hour*s.hourly_demand_multipliers[static_cast<std::size_t>(m.hour)];tripCounts.push_back(trips);totalDemand+=trips;}
            double lastUnserved=0;std::size_t lastUnreachable=0;
            for(std::size_t iteration=1;iteration<=iterations;++iteration){
                std::vector<double> auxiliary(flows.size(),0.0);double unservedNow=0;std::size_t unreachableNow=0;
                double auxiliaryTurnDelay=0.0;
                for(std::size_t i=0;i<s.od_demands.size();++i){
                    const double trips=tripCounts[i];if(trips<=eps)continue;const auto& od=s.od_demands[i];
                    const auto route=path_for(zi.at(od.origin_zone),zi.at(od.destination_zone),s,adjacency,flows,caps,to,turnRules);
                    if(route.edges.empty()){unservedNow+=trips;++unreachableNow;}
                    else{
                        for(const auto edge:route.edges)auxiliary[edge]+=trips;
                        auxiliaryTurnDelay+=trips*route.turn_delay_minutes;
                    }
                }
                const double alpha=1.0/static_cast<double>(iteration);
                for(std::size_t i=0;i<flows.size();++i)flows[i]+=alpha*(auxiliary[i]-flows[i]);
                turnDelayVehicleMinutes+=alpha*(auxiliaryTurnDelay-turnDelayVehicleMinutes);
                lastUnserved=unservedNow;lastUnreachable=unreachableNow;
            }
            unserved=lastUnserved;m.unreachable_od_pairs=lastUnreachable;m.total_od_trips=static_cast<double>(totalDemand);
            m.unserved_od_trips=lastUnserved;m.served_od_trips=std::max(0.0,m.total_od_trips-m.unserved_od_trips);
        }else{
            for(std::size_t i=0;i<flows.size();++i){flows[i]=s.roads[i].baseline_demand*s.hourly_demand_multipliers[static_cast<std::size_t>(m.hour)];totalDemand+=flows[i];}
        }
        long double weightedTime=0,effectiveCapacity=0,linkVolume=0;
        for(std::size_t i=0;i<s.roads.size();++i){
            const auto& r=s.roads[i];RoadMetrics rm;rm.id=r.id;rm.from_zone=r.from_zone;rm.to_zone=r.to_zone;
            rm.demand_vehicles=flows[i];rm.capacity_factor=factors[i];rm.disrupted=factors[i]<1.0-eps;rm.effective_capacity_vehicles=caps[i];
            linkVolume+=flows[i];effectiveCapacity+=caps[i];if(rm.disrupted)++m.disrupted_roads;
            if(caps[i]<=eps){rm.closed=true;rm.travel_time_minutes=r.free_flow_minutes*5.0;++m.closed_roads;if(!odMode)unserved+=flows[i];}
            else{rm.utilization=flows[i]/caps[i];m.maximum_open_road_utilization=std::max(m.maximum_open_road_utilization,rm.utilization);
                if(rm.utilization>1.0)++m.congested_roads;rm.travel_time_minutes=travel_cost(r,flows[i],caps[i]);}
            weightedTime+=static_cast<long double>(flows[i])*rm.travel_time_minutes;m.roads.push_back(std::move(rm));
        }
        m.total_link_volume_vehicles=static_cast<double>(linkVolume);
        m.total_turn_delay_vehicle_minutes=turnDelayVehicleMinutes;
        m.total_demand_vehicles=static_cast<double>(totalDemand);m.unserved_demand_vehicles=static_cast<double>(unserved);
        m.unserved_demand_share=totalDemand<=eps?0.0:static_cast<double>(unserved/totalDemand);
        m.network_capacity_availability=nominalCapacity<=eps?1.0:static_cast<double>(effectiveCapacity/nominalCapacity);
        const double denominator=odMode?m.served_od_trips:m.total_demand_vehicles;
        m.demand_weighted_travel_time_minutes=denominator<=eps?0.0:static_cast<double>((weightedTime+turnDelayVehicleMinutes)/denominator);
        results.push_back(std::move(m));
    }
    return results;
}
} // namespace icarus
