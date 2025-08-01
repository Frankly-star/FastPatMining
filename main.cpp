#include <iostream>
#include <map>
#include <unordered_set>
#include <algorithm>
#include <fstream>
#include <time.h>
#include <vector>
#include <cstdio>
#include <cstring>
#include <thread>
#include <atomic>
#include <chrono>
#include <mutex>
#include "Graph.h"
#include "GSpanEdge.h"
#include "DFSCode.h"
#include "GSpanEdge.h"
#include "Variable.h"
#include "Sketch.h"

using namespace std;


template <typename NodeType, typename EdgeType>
struct gEdgeComparator{
    bool operator()(const GSpanEdge<NodeType, EdgeType>& a, const GSpanEdge<NodeType, EdgeType>& b) const {
        return a.compareTo(b,a) < 0;
    }
};
template struct gEdgeComparator<int, double>;


map<GSpanEdge<int, double>, shared_ptr<DFSCode<int, double>>, gEdgeComparator<int, double>> initials;
vector<HPListGraph<int, double>> result;
unordered_map<int, unordered_set<int>> neighborLabels;
int calMNI=0;

std::atomic<size_t> memory_peak(0);  // 内存峰值记录
std::mutex file_mutex;               // 文件写入互斥锁
std::atomic<bool> monitoring(true);  // 监控线程控制标志

// 获取当前内存占用（字节）
size_t get_current_memory() {
    FILE* file = fopen("/proc/self/status", "r");
    if (!file) return 0;

    char line[128];
    size_t mem = 0;

    while (fgets(line, sizeof(line), file)) {
        if (strncmp(line, "VmRSS:", 6) == 0) {  // 物理内存使用量
            unsigned long kb;
            if (sscanf(line + 6, " %lu kB", &kb) == 1) 
                mem = kb * 1024;
            break;
        }
    }
    fclose(file);
    return mem;
}

// 监控线程：持续更新内存峰值
void memory_monitor() {
    while (monitoring.load()) {
        size_t mem = get_current_memory();
        
        // 原子性更新峰值（无锁CAS操作）
        size_t current = memory_peak.load(std::memory_order_relaxed);
        while (mem > current) {
            if (memory_peak.compare_exchange_weak(current, mem, 
                                               std::memory_order_relaxed)) {
                break;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));  // 100ms采样间隔
    }
}

// 记录当前峰值并重置（线程安全）
void record_peak_reset(const char* event_name) {
    // 原子性获取并归零
    size_t peak = memory_peak.exchange(0, std::memory_order_relaxed);

    // 线程安全写入文件
    std::lock_guard<std::mutex> lock(file_mutex);
    FILE* out = fopen("memory_peaks.log", "a");
    if (out) {
        fprintf(out, " %s - Peak: %.2f MB\n", 
                event_name, peak / (1024.0 * 1024.0));
        fclose(out);
    }
}


int main() {
    std::thread monitor(memory_monitor);
    vector<int> freqlist={264,352,440,528};
    for(int freqThreshold:freqlist)
    {
        double shortestDistance=2;
        int k=10;
        int extendedgenum=3;
        clock_t start,end;
        clock_t end1,end2,end3;
        //graph.setReachablePaths();
        int cal;
        double avtime=0;
        for(int i=1;i<2;i++){
            Graph graph(1, freqThreshold,shortestDistance+1);
            graph.loadFromFile("./DataSet/Covid.lg");
            vector<int> sortedFrequentLabels = graph.getSortedFreqLabels();
            graph.printFreqNodes();
            graph.setShortestPaths_1hop();
            Sketch sketch(shortestDistance+1,freqThreshold,k,extendedgenum,i);
            sketch.loadFromFile("./DataSet/sketch.lg", graph);
            //sketch.createMetaPaths();
            sketch.createMetaPaths2();
            start = clock();
            //sketch.createMetaPaths3();
            //sketch.setPseudoEdges(graph);
            sketch.setPaths(graph);
            cal=calMNI;
            end1=clock();
            sketch.setPathsBatch(graph);
            // sketch.createNodeSignatures(graph);
            end2=clock();
            // sketch.makePattern();
            // end3=clock();
            // sketch.printResult();
            // end = clock();
            //write output file with the following information:
            //1- time
            //2- number of resulted patterns
            //3- the list of frequent subgraphs
            ofstream of;
            of.open("output.txt",ios::app);
            of<<"freqThreshold is: "<<freqThreshold<<endl;
            of<<"setPaths calculate MNI number: "<<cal<<endl;
            of<<"total calculate MNI number: "<<calMNI<<endl;
            calMNI=0;
            of<<"setPaths time is: "<<(double)(end1 - start)/(CLOCKS_PER_SEC)<<endl;
            of<<"createNodeSignatures time is: "<<(double)(end2 - end1)/(CLOCKS_PER_SEC)<<endl;
            of<<"makePattern time is: "<<(double)(end3 - end2)/(CLOCKS_PER_SEC)<<endl;
            of<<"total time is: "<<(double)(end - start)/(CLOCKS_PER_SEC)<<endl<<endl;
            of.close();
            avtime+=(double)(end-start);
        }
        ofstream of;
        of.open("output.txt",ios::app);
        of<<"average time is : "<< avtime/4.0<<endl<<endl<<endl<<endl;
        of.close();
        // 记录并重置峰值
        char event[32];
        sprintf(event, "Frequent Threshold-%d", freqThreshold);
        record_peak_reset(event);


    }
        // 清理
    monitoring = false;
    monitor.join();
    return 0;


}
