#include "icarus/report.hpp"
#include "icarus/network_analysis.hpp"
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <system_error>

namespace icarus { namespace {
std::string escape_json(const std::string& value){
    std::ostringstream out;
    for(unsigned char c:value){
        switch(c){case '"':out<<"\\\"";break;case '\\':out<<"\\\\";break;case '\b':out<<"\\b";break;
        case '\f':out<<"\\f";break;case '\n':out<<"\\n";break;case '\r':out<<"\\r";break;case '\t':out<<"\\t";break;
        default:if(c<0x20){const char h[]="0123456789abcdef";out<<"\\u00"<<h[(c>>4)&15]<<h[c&15];}else out<<static_cast<char>(c);}
    }return out.str();
}
void write_string_array(std::ostringstream& out, const std::vector<std::string>& values){
    out << '[';
    for(std::size_t i=0;i<values.size();++i){
        if(i!=0)out << ", ";
        out << '"' << escape_json(values[i]) << '"';
    }
    out << ']';
}
}
std::string to_json(const Scenario& s,const std::vector<StepMetrics>& results){
    const auto topology = analyze_network_topology(s);
    std::ostringstream o;o<<std::fixed<<std::setprecision(4);
    o<<"{\n  \"engine\": \"ICARUS\",\n  \"schema_version\": 1,\n  \"scenario\": \""<<escape_json(s.name)<<"\",\n"
     <<"  \"demand_profile_source\": \""<<escape_json(s.demand_profile_source)<<"\",\n"
     <<"  \"od_assignment_enabled\": "<<(s.od_demands.empty()?"false":"true")<<",\n"
     <<"  \"turn_restrictions_enabled\": "<<(s.turn_restrictions.empty()?"false":"true")<<",\n"
     <<"  \"network_topology\": {\n"
     <<"    \"analysis_scope\": \"static_network_topology\",\n"
     <<"    \"zone_count\": "<<topology.zone_count<<",\n"
     <<"    \"road_count\": "<<topology.road_count<<",\n"
     <<"    \"weakly_connected_components\": "<<topology.weakly_connected_components<<",\n"
     <<"    \"strongly_connected_components\": "<<topology.strongly_connected_components<<",\n"
     <<"    \"largest_weak_component_zones\": "<<topology.largest_weak_component_zones<<",\n"
     <<"    \"largest_strong_component_zones\": "<<topology.largest_strong_component_zones<<",\n"
     <<"    \"isolated_zones\": "<<topology.isolated_zones<<",\n"
     <<"    \"articulation_zone_count\": "<<topology.articulation_zone_count<<",\n"
     <<"    \"articulation_zone_ids\": ";
    write_string_array(o,topology.articulation_zone_ids);
    o<<",\n    \"bridge_road_count\": "<<topology.bridge_road_count<<",\n"
     <<"    \"bridge_road_ids\": ";
    write_string_array(o,topology.bridge_road_ids);
    o<<",\n    \"interpretation\": \"Strong components preserve road direction. Weak connectivity, bridge roads, and articulation zones use an undirected view. Structural indicators do not model traffic volume, capacity, turn restrictions, or scheduled disruptions.\"\n"
     <<"  },\n  \"steps\": [\n";
    for(std::size_t i=0;i<results.size();++i){const auto& m=results[i];
        o<<"    {\n      \"step\": "<<m.step<<",\n      \"hour\": "<<m.hour<<",\n      \"population\": "<<m.population<<",\n      \"metrics\": {\n"
         <<"        \"demand_weighted_travel_time_minutes\": "<<m.demand_weighted_travel_time_minutes<<",\n"
         <<"        \"total_turn_delay_vehicle_minutes\": "<<m.total_turn_delay_vehicle_minutes<<",\n"
         <<"        \"total_demand_vehicles\": "<<m.total_demand_vehicles<<",\n"
         <<"        \"unserved_demand_vehicles\": "<<m.unserved_demand_vehicles<<",\n"
         <<"        \"unserved_demand_share\": "<<m.unserved_demand_share<<",\n"
         <<"        \"total_link_volume_vehicles\": "<<m.total_link_volume_vehicles<<",\n"
         <<"        \"total_od_trips\": "<<m.total_od_trips<<",\n"
         <<"        \"served_od_trips\": "<<m.served_od_trips<<",\n"
         <<"        \"unserved_od_trips\": "<<m.unserved_od_trips<<",\n"
         <<"        \"unreachable_od_pairs\": "<<m.unreachable_od_pairs<<",\n"
         <<"        \"od_assignment_enabled\": "<<(m.od_assignment_enabled?"true":"false")<<",\n"
         <<"        \"network_capacity_availability\": "<<m.network_capacity_availability<<",\n"
         <<"        \"maximum_open_road_utilization\": "<<m.maximum_open_road_utilization<<",\n"
         <<"        \"service_coverage\": "<<m.service_coverage<<",\n"
         <<"        \"risk_weighted_service_coverage\": "<<m.risk_weighted_service_coverage<<",\n"
         <<"        \"congested_roads\": "<<m.congested_roads<<",\n"
         <<"        \"disrupted_roads\": "<<m.disrupted_roads<<",\n"
         <<"        \"closed_roads\": "<<m.closed_roads<<"\n      },\n      \"roads\": [\n";
        for(std::size_t j=0;j<m.roads.size();++j){const auto& r=m.roads[j];
            o<<"        {\"id\": \""<<escape_json(r.id)<<"\", \"from_zone\": \""<<escape_json(r.from_zone)
             <<"\", \"to_zone\": \""<<escape_json(r.to_zone)<<"\", \"demand_vehicles\": "<<r.demand_vehicles
             <<", \"effective_capacity_vehicles\": "<<r.effective_capacity_vehicles<<", \"capacity_factor\": "<<r.capacity_factor
             <<", \"utilization\": ";if(r.closed)o<<"null";else o<<r.utilization;
            o<<", \"travel_time_minutes\": "<<r.travel_time_minutes<<", \"disrupted\": "<<(r.disrupted?"true":"false")
             <<", \"closed\": "<<(r.closed?"true":"false")<<"}";if(j+1!=m.roads.size())o<<',';o<<'\n';
        }
        o<<"      ]\n    }";if(i+1!=results.size())o<<',';o<<'\n';
    }o<<"  ]\n}\n";return o.str();
}
void write_report(const std::filesystem::path& p,const std::string& contents){
    if(p.empty())throw std::invalid_argument("output path must not be empty");
    const auto parent=p.parent_path();if(!parent.empty()){std::error_code ec;std::filesystem::create_directories(parent,ec);if(ec)throw std::runtime_error("Cannot create report directory: "+ec.message());}
    auto tmp=p;tmp+=".tmp";if(std::filesystem::exists(tmp))throw std::runtime_error("Refusing to overwrite existing temporary report: "+tmp.string());
    {std::ofstream f(tmp,std::ios::binary|std::ios::trunc);if(!f)throw std::runtime_error("Cannot create report: "+tmp.string());f<<contents;f.flush();if(!f)throw std::runtime_error("Failed writing report: "+tmp.string());}
    if(std::filesystem::is_directory(p)){std::error_code ec;std::filesystem::remove(tmp,ec);throw std::runtime_error("Report output path is a directory: "+p.string());}
    auto bak=p;bak+=".bak";const bool existed=std::filesystem::exists(p);
    if(existed&&std::filesystem::exists(bak)){std::error_code ec;std::filesystem::remove(tmp,ec);throw std::runtime_error("Report backup already exists: "+bak.string());}
    std::error_code ec;if(existed){std::filesystem::rename(p,bak,ec);if(ec){std::error_code clean;std::filesystem::remove(tmp,clean);throw std::runtime_error("Cannot preserve existing report: "+ec.message());}}
    std::filesystem::rename(tmp,p,ec);if(ec){if(existed){std::error_code restore;std::filesystem::rename(bak,p,restore);}std::error_code clean;std::filesystem::remove(tmp,clean);throw std::runtime_error("Cannot finalize report: "+ec.message());}
    if(existed){std::error_code clean;std::filesystem::remove(bak,clean);}
}
} // namespace icarus
