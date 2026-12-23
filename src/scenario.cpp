#include "icarus/scenario.hpp"
#include "csv.hpp"
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace icarus {
namespace {
const std::vector<std::string> zone_columns={"id","name","population","service_capacity","baseline_risk"};
const std::vector<std::string> road_columns={"id","from_zone","to_zone","capacity_vehicles","free_flow_minutes","baseline_demand"};
const std::vector<std::string> event_columns={"id","road_id","start_step","end_step","capacity_factor","description"};
const std::vector<std::string> profile_columns={"hour","multiplier"};
const std::vector<std::string> od_columns={"id","origin_zone","destination_zone","trips_per_hour"};
const std::vector<std::string> turn_columns={"id","from_road_id","to_road_id","penalty_minutes","prohibited"};
const std::string& field(const detail::CsvTable& t,const std::vector<std::string>& r,const std::string& c){return r.at(t.columns.at(c));}
long long parse_integer(const std::string& v,const std::string& n,const std::filesystem::path& p){
    std::size_t used=0; long long x=0; try{x=std::stoll(v,&used);}catch(...){throw std::runtime_error(p.string()+": invalid integer for '"+n+"': "+v);}
    if(used!=v.size()||x<0) throw std::runtime_error(p.string()+": expected non-negative integer for '"+n+"'");
    return x;
}
double parse_number(const std::string& v,const std::string& n,const std::filesystem::path& p){
    std::size_t used=0; double x=0; try{x=std::stod(v,&used);}catch(...){throw std::runtime_error(p.string()+": invalid number for '"+n+"': "+v);}
    if(used!=v.size()||!std::isfinite(x)) throw std::runtime_error(p.string()+": expected finite number for '"+n+"'");
    return x;
}
void require_text(const std::string& v,const std::string& n,const std::filesystem::path& p){if(v.empty())throw std::runtime_error(p.string()+": field '"+n+"' must not be empty");}
std::size_t as_size(long long v,const std::string& n,const std::filesystem::path& p){
    if(static_cast<unsigned long long>(v)>static_cast<unsigned long long>(std::numeric_limits<std::size_t>::max()))throw std::runtime_error(p.string()+": '"+n+"' too large");
    return static_cast<std::size_t>(v);
}
}
Scenario load_scenario(const std::filesystem::path& directory){
    if(!std::filesystem::is_directory(directory))throw std::runtime_error("Scenario directory does not exist: "+directory.string());
    const auto zp=directory/"zones.csv", rp=directory/"roads.csv", ep=directory/"events.csv";
    const auto pp=directory/"demand_profile.csv", op=directory/"od_demand.csv", tp=directory/"turn_restrictions.csv";
    const auto zt=detail::read_csv(zp,zone_columns), rt=detail::read_csv(rp,road_columns), et=detail::read_csv(ep,event_columns);
    Scenario s; s.name=directory.filename().string(); if(s.name.empty())s.name="scenario";
    if(std::filesystem::exists(pp)){
        const auto t=detail::read_csv(pp,profile_columns);
        if(t.rows.size()!=24)throw std::runtime_error(pp.string()+": exactly 24 hourly rows are required");
        std::array<bool,24> seen{};
        for(const auto& r:t.rows){
            const auto h=parse_integer(field(t,r,"hour"),"hour",pp); if(h>23)throw std::runtime_error(pp.string()+": hour must be 0..23");
            const auto i=static_cast<std::size_t>(h); if(seen[i])throw std::runtime_error(pp.string()+": duplicate hour "+std::to_string(h));
            const double m=parse_number(field(t,r,"multiplier"),"multiplier",pp); if(m<0||m>10)throw std::runtime_error(pp.string()+": multiplier must be 0..10");
            s.hourly_demand_multipliers[i]=m; seen[i]=true;
        } s.demand_profile_source="csv";
    }
    std::unordered_set<std::string> zone_ids; long long population=0;
    for(const auto& r:zt.rows){
        Zone z; z.id=field(zt,r,"id"); z.name=field(zt,r,"name"); require_text(z.id,"id",zp); require_text(z.name,"name",zp);
        if(!zone_ids.insert(z.id).second)throw std::runtime_error(zp.string()+": duplicate zone id '"+z.id+"'");
        z.population=parse_integer(field(zt,r,"population"),"population",zp);
        z.service_capacity=parse_integer(field(zt,r,"service_capacity"),"service_capacity",zp);
        z.baseline_risk=parse_number(field(zt,r,"baseline_risk"),"baseline_risk",zp);
        if(z.population>1000000000LL||z.service_capacity>1000000000LL||z.baseline_risk<0||z.baseline_risk>1)
            throw std::runtime_error(zp.string()+": zone values outside supported range");
        if(population>std::numeric_limits<long long>::max()-z.population)throw std::runtime_error(zp.string()+": population total overflow");
        population+=z.population; s.zones.push_back(std::move(z));
    }
    if(s.zones.empty())throw std::runtime_error(zp.string()+": at least one zone is required");
    std::unordered_set<std::string> road_ids;
    std::unordered_map<std::string,const Road*> roads_by_id;
    s.roads.reserve(rt.rows.size());
    for(const auto& r:rt.rows){
        Road x; x.id=field(rt,r,"id"); x.from_zone=field(rt,r,"from_zone"); x.to_zone=field(rt,r,"to_zone");
        require_text(x.id,"id",rp); require_text(x.from_zone,"from_zone",rp); require_text(x.to_zone,"to_zone",rp);
        if(!road_ids.insert(x.id).second)throw std::runtime_error(rp.string()+": duplicate road id '"+x.id+"'");
        if(!zone_ids.count(x.from_zone)||!zone_ids.count(x.to_zone)||x.from_zone==x.to_zone)throw std::runtime_error(rp.string()+": road '"+x.id+"' has invalid zone references");
        x.capacity_vehicles=parse_number(field(rt,r,"capacity_vehicles"),"capacity_vehicles",rp);
        x.free_flow_minutes=parse_number(field(rt,r,"free_flow_minutes"),"free_flow_minutes",rp);
        x.baseline_demand=parse_number(field(rt,r,"baseline_demand"),"baseline_demand",rp);
        if(x.capacity_vehicles<=0||x.capacity_vehicles>1e9||x.free_flow_minutes<=0||x.free_flow_minutes>1e6||x.baseline_demand<0||x.baseline_demand>1e9)
            throw std::runtime_error(rp.string()+": road values outside supported range");
        s.roads.push_back(std::move(x));
        roads_by_id.emplace(s.roads.back().id,&s.roads.back());
    }
    if(s.roads.empty())throw std::runtime_error(rp.string()+": at least one road is required");
    if(std::filesystem::exists(tp)){
        const auto t=detail::read_csv(tp,turn_columns);
        if(t.rows.size()>50000)throw std::runtime_error(tp.string()+": at most 50,000 turn restriction rows are supported");
        std::unordered_set<std::string> ids;
        std::unordered_map<std::string,std::unordered_set<std::string>> pairs;
        for(const auto& r:t.rows){
            TurnRestriction turn; turn.id=field(t,r,"id"); turn.from_road_id=field(t,r,"from_road_id"); turn.to_road_id=field(t,r,"to_road_id");
            require_text(turn.id,"id",tp); require_text(turn.from_road_id,"from_road_id",tp); require_text(turn.to_road_id,"to_road_id",tp);
            if(!ids.insert(turn.id).second)throw std::runtime_error(tp.string()+": duplicate turn restriction id '"+turn.id+"'");
            const auto from=roads_by_id.find(turn.from_road_id), to=roads_by_id.find(turn.to_road_id);
            if(from==roads_by_id.end()||to==roads_by_id.end())throw std::runtime_error(tp.string()+": turn restriction '"+turn.id+"' references an unknown road");
            if(from->second->to_zone!=to->second->from_zone)throw std::runtime_error(tp.string()+": turn restriction '"+turn.id+"' joins roads that do not meet");
            if(!pairs[turn.from_road_id].insert(turn.to_road_id).second)throw std::runtime_error(tp.string()+": duplicate restriction for road pair '"+turn.from_road_id+"' to '"+turn.to_road_id+"'");
            turn.penalty_minutes=parse_number(field(t,r,"penalty_minutes"),"penalty_minutes",tp);
            if(turn.penalty_minutes<0||turn.penalty_minutes>1e6)throw std::runtime_error(tp.string()+": penalty_minutes must be 0..1,000,000");
            const auto prohibited=field(t,r,"prohibited");
            if(prohibited!="true"&&prohibited!="false")throw std::runtime_error(tp.string()+": prohibited must be true or false");
            turn.prohibited=prohibited=="true";
            if(turn.prohibited&&turn.penalty_minutes!=0.0)throw std::runtime_error(tp.string()+": prohibited turns must have a zero penalty");
            s.turn_restrictions.push_back(std::move(turn));
        }
    }
    if(std::filesystem::exists(op)){
        const auto t=detail::read_csv(op,od_columns);
        if(t.rows.size()>10000)throw std::runtime_error(op.string()+": at most 10,000 OD demand rows are supported");
        std::unordered_set<std::string> ids;
        for(const auto& r:t.rows){
            OriginDestinationDemand d; d.id=field(t,r,"id"); d.origin_zone=field(t,r,"origin_zone"); d.destination_zone=field(t,r,"destination_zone");
            require_text(d.id,"id",op); require_text(d.origin_zone,"origin_zone",op); require_text(d.destination_zone,"destination_zone",op);
            if(!ids.insert(d.id).second)throw std::runtime_error(op.string()+": duplicate OD id '"+d.id+"'");
            if(!zone_ids.count(d.origin_zone)||!zone_ids.count(d.destination_zone)||d.origin_zone==d.destination_zone)
                throw std::runtime_error(op.string()+": OD '"+d.id+"' has invalid zone references");
            d.trips_per_hour=parse_number(field(t,r,"trips_per_hour"),"trips_per_hour",op);
            if(d.trips_per_hour<0||d.trips_per_hour>1e9)throw std::runtime_error(op.string()+": trips_per_hour must be 0..1,000,000,000");
            s.od_demands.push_back(std::move(d));
        }
    }
    std::unordered_set<std::string> event_ids;
    for(const auto& r:et.rows){
        Disruption e; e.id=field(et,r,"id"); e.road_id=field(et,r,"road_id"); e.description=field(et,r,"description");
        require_text(e.id,"id",ep); require_text(e.road_id,"road_id",ep); require_text(e.description,"description",ep);
        if(!event_ids.insert(e.id).second)throw std::runtime_error(ep.string()+": duplicate event id '"+e.id+"'");
        if(!road_ids.count(e.road_id))throw std::runtime_error(ep.string()+": event '"+e.id+"' references unknown road");
        const auto start=parse_integer(field(et,r,"start_step"),"start_step",ep), end=parse_integer(field(et,r,"end_step"),"end_step",ep);
        if(end<=start)throw std::runtime_error(ep.string()+": event end_step must exceed start_step");
        e.start_step=as_size(start,"start_step",ep); e.end_step=as_size(end,"end_step",ep);
        e.capacity_factor=parse_number(field(et,r,"capacity_factor"),"capacity_factor",ep);
        if(e.capacity_factor<0||e.capacity_factor>1)throw std::runtime_error(ep.string()+": capacity_factor must be 0..1");
        s.disruptions.push_back(std::move(e));
    }
    return s;
}
} // namespace icarus
