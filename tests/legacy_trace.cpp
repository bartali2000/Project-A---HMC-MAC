#include "pairing_vault.hpp"
#include <iostream>
#include <random>
#include <numeric>
using namespace hmc_mac::model;
void dump(const VaultEdge& e) {
    std::cout << e.cycle << ' ' << e.read_address.value_or(-1) << ' ' << e.accepted << e.finished;
    if(e.response) {
        std::cout << " r " << e.response->byte_address << ' ' << e.response->valid_words;
        for(auto v:e.response->words) std::cout << ' ' << v;
    }
}
int main(){
    std::mt19937 random(20261230);
    for(unsigned bytes:{12,16,32,64,128,256}){
        std::vector<int32_t> memory(512);
        std::iota(memory.begin(),memory.end(),-300);
        std::vector<unsigned> delays(6000);
        for(auto& delay:delays) delay=1+random()%13;
        SingleVault reader(memory,delays,bytes);
        PairingVault pairs(SingleVault(memory,delays,bytes));
        for(unsigned n=1;n<=128;n++){
            unsigned start=(n%5)*bytes;
            reader.start(start,n);
            for(int i=0;i<5000;i++){
                auto e=reader.step(random()%3==0);
                dump(e); std::cout << '\n';
                if(e.finished) break;
                if(i==4999) return 2;
            }
            pairs.start(start,n);
            unsigned sent=0;
            std::optional<HostGroup> host;
            for(int i=0;i<5000;i++){
                if(!host && sent<n && random()%3==0) {
                    host.emplace();
                    for(auto& word:*host) word=int32_t(random()%100000)-50000;
                }
                auto e=pairs.step(host,random()%3==0);
                dump(e.reader);
                std::cout << " p " << e.host_ready << e.host_accepted << e.pairs_accepted << e.finished;
                for(auto pair:e.pairs) std::cout << ' ' << pair.host << ' ' << pair.memory;
                std::cout << '\n';
                if(e.host_accepted){host.reset();sent+=4;}
                if(e.finished) break;
                if(i==4999) return 3;
            }
        }
    }
}
