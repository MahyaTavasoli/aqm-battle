#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/flow-monitor-module.h"
#include "ns3/traffic-control-module.h"
#include <string>
#include <iostream>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("AqmBattle");

int main(int argc, char *argv[]) {
    // Default simulation settings
    std::string aqm = "DropTail";
    double bottleneckRate = 10;   // Mbps
    double bottleneckDelay = 20;  // ms
    double simulationTime = 60.0; // seconds

    CommandLine cmd;
    cmd.AddValue("aqm", "AQM algorithm: DropTail, RED, CoDel", aqm);
    cmd.AddValue("bottleneckRate", "Bottleneck bandwidth in Mbps", bottleneckRate);
    cmd.Parse(argc, argv);

    // Global settings
    Config::SetDefault("ns3::TcpL4Protocol::SocketType", StringValue("ns3::TcpNewReno"));

    // Create nodes: 3 left clients, 2 right servers, 2 routers
    NodeContainer leftNodes, rightNodes, routers;
    leftNodes.Create(3);
    rightNodes.Create(2);
    routers.Create(2);

    // Install Internet stack on all nodes
    InternetStackHelper internet;
    internet.InstallAll();

    // Fast LAN links helper
    PointToPointHelper fastLink;
    fastLink.SetDeviceAttribute("DataRate", StringValue("1Gbps"));
    fastLink.SetChannelAttribute("Delay", StringValue("2ms"));

    // Connect left clients to left router (routers.Get(0))
    for (int i = 0; i < 3; i++) {
        NetDeviceContainer devices = fastLink.Install(leftNodes.Get(i), routers.Get(0));
        Ipv4AddressHelper address;
        std::string subnet = "10.1." + std::to_string(i+1) + ".0";
        address.SetBase(subnet.c_str(), "255.255.255.0");
        address.Assign(devices);
    }

    // Connect right servers to right router (routers.Get(1))
    for (int i = 0; i < 2; i++) {
        NetDeviceContainer devices = fastLink.Install(routers.Get(1), rightNodes.Get(i));
        Ipv4AddressHelper address;
        std::string subnet = "10.2." + std::to_string(i+1) + ".0";
        address.SetBase(subnet.c_str(), "255.255.255.0");
        address.Assign(devices);
    }

    // Bottleneck link between the two routers
    PointToPointHelper bottleneck;
    bottleneck.SetDeviceAttribute("DataRate", StringValue(std::to_string(bottleneckRate) + "Mbps"));
    bottleneck.SetChannelAttribute("Delay", StringValue(std::to_string(bottleneckDelay) + "ms"));
    NetDeviceContainer bottleneckDevs = bottleneck.Install(routers.Get(0), routers.Get(1));
    Ipv4AddressHelper addressBottleneck;
    addressBottleneck.SetBase("10.0.0.0", "255.255.255.0");
    addressBottleneck.Assign(bottleneckDevs);

    // Enable routing
    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

        // ---------- Traffic Generation ----------
    // UDP stream (real-time traffic) from leftNodes(1) to rightNodes(1)
    uint16_t udpPort = 5001;
    PacketSinkHelper udpSink("ns3::UdpSocketFactory",
        InetSocketAddress(Ipv4Address::GetAny(), udpPort));
    ApplicationContainer sinkAppUdp = udpSink.Install(rightNodes.Get(1));
    sinkAppUdp.Start(Seconds(1.0));
    sinkAppUdp.Stop(Seconds(simulationTime));

    OnOffHelper onoffUdp("ns3::UdpSocketFactory",
        InetSocketAddress("10.2.2.2", udpPort));  // rightNodes(1) IP
    onoffUdp.SetConstantRate(DataRate("500kbps"));
    onoffUdp.SetAttribute("PacketSize", UintegerValue(1000));
    ApplicationContainer udpClient = onoffUdp.Install(leftNodes.Get(1));
    udpClient.Start(Seconds(2.0));
    udpClient.Stop(Seconds(simulationTime - 1));

    // TCP bulk flow from leftNodes(0) to rightNodes(0)
    uint16_t tcpPort = 5000;
    PacketSinkHelper tcpSink("ns3::TcpSocketFactory",
        InetSocketAddress(Ipv4Address::GetAny(), tcpPort));
    ApplicationContainer sinkAppTcp = tcpSink.Install(rightNodes.Get(0));
    sinkAppTcp.Start(Seconds(1.0));
    sinkAppTcp.Stop(Seconds(simulationTime));

    BulkSendHelper bulkSend("ns3::TcpSocketFactory",
        InetSocketAddress("10.2.1.2", tcpPort));  // rightNodes(0) IP
    bulkSend.SetAttribute("MaxBytes", UintegerValue(0)); // unlimited
    ApplicationContainer tcpClient = bulkSend.Install(leftNodes.Get(0));
    tcpClient.Start(Seconds(2.0));
    tcpClient.Stop(Seconds(simulationTime - 1)); 

    // ---------- AQM Queue Disc on Bottleneck ----------
    // Point to the left router's bottleneck device
    Ptr<NetDevice> bottleneckDevice = bottleneckDevs.Get(0);

    // Clear any existing queue disc (optional but clean)
    TrafficControlHelper tchReset;
    tchReset.Uninstall(bottleneckDevice);

    // Create a new TrafficControlHelper and set root queue disc
    TrafficControlHelper tch;
    if (aqm == "DropTail") {
        tch.SetRootQueueDisc("ns3::FifoQueueDisc",
                             "MaxSize", QueueSizeValue(QueueSize("100p")));
    } else if (aqm == "RED") {
        // Configure RED parameters before installing
        Config::SetDefault("ns3::RedQueueDisc::MinTh", DoubleValue(5));
        Config::SetDefault("ns3::RedQueueDisc::MaxTh", DoubleValue(15));
        Config::SetDefault("ns3::RedQueueDisc::QW", DoubleValue(0.002));
        Config::SetDefault("ns3::RedQueueDisc::LInterm", DoubleValue(0.1));
        Config::SetDefault("ns3::RedQueueDisc::LinkBandwidth",
                           DataRateValue(DataRate(std::to_string(bottleneckRate) + "Mbps")));
        Config::SetDefault("ns3::RedQueueDisc::LinkDelay",
                           TimeValue(MilliSeconds(bottleneckDelay)));
        tch.SetRootQueueDisc("ns3::RedQueueDisc",
                             "MaxSize", QueueSizeValue(QueueSize("100p")));
    } else if (aqm == "CoDel") {
        // CoDel default interval=100ms, target=5ms – good for our case
        tch.SetRootQueueDisc("ns3::CoDelQueueDisc",
                             "MaxSize", QueueSizeValue(QueueSize("100p")));
    } else {
        std::cerr << "Unknown AQM algorithm: " << aqm << std::endl;
        return 1;
    }

    // Install the chosen queue disc on the bottleneck device
    tch.Install(bottleneckDevice);

    std::cout << "Installed AQM: " << aqm << " on bottleneck." << std::endl;


    // ---------- FlowMonitor Setup ----------
    FlowMonitorHelper flowmon;
    Ptr<FlowMonitor> monitor = flowmon.InstallAll();


        Simulator::Stop(Seconds(simulationTime));
    Simulator::Run();

    // ---------- Collect and Export Metrics ----------
    monitor->CheckForLostPackets();
    Ptr<Ipv4FlowClassifier> classifier = DynamicCast<Ipv4FlowClassifier>(flowmon.GetClassifier());
    std::map<FlowId, FlowMonitor::FlowStats> stats = monitor->GetFlowStats();

    // Open CSV file named results-<aqm>.csv
    std::string csvFileName = "results-" + aqm + ".csv";
    std::ofstream csvFile(csvFileName);
    csvFile << "Protocol,Source,Destination,TxBytes,RxBytes,Throughput_kbps,MeanDelay_ms,LossRate\n";

    for (auto &flow : stats) {
        Ipv4FlowClassifier::FiveTuple t = classifier->FindFlow(flow.first);
        // Determine protocol string
        std::string proto = (t.protocol == 6) ? "TCP" : "UDP";

        // Throughput in kbps (goodput, over active time)
        double duration = simulationTime - 2.0; // traffic started at 2s
        double throughput = flow.second.rxBytes * 8.0 / duration / 1000.0;

        // Mean delay in ms (safe if no packets received)
        double meanDelay = 0.0;
        if (flow.second.rxPackets > 0) {
            meanDelay = flow.second.delaySum.GetSeconds() / flow.second.rxPackets * 1000.0;
        }

        // Packet loss ratio
        double lossRate = 0.0;
        if (flow.second.txPackets > 0) {
            lossRate = (double)(flow.second.txPackets - flow.second.rxPackets) / flow.second.txPackets;
        }

        csvFile << proto << ","
                << t.sourceAddress << ":" << t.sourcePort << ","
                << t.destinationAddress << ":" << t.destinationPort << ","
                << flow.second.txBytes << ","
                << flow.second.rxBytes << ","
                << throughput << ","
                << meanDelay << ","
                << lossRate << "\n";
    }

    csvFile.close();
    std::cout << "Metrics saved to " << csvFileName << std::endl;

    Simulator::Destroy();
    std::cout << "Topology built and simulation finished." << std::endl;
    return 0;
}
