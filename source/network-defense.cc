
#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/flow-monitor-module.h"

#include <fstream>
#include <iomanip>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("NetworkDefense");

int main(int argc, char* argv[])
{
    uint32_t tcpPacketSize = 1024;
    uint32_t udpPacketSize = 1024;

    CommandLine cmd(__FILE__);
    cmd.AddValue("tcpPacketSize", "TCP packet size", tcpPacketSize);
    cmd.AddValue("udpPacketSize", "UDP packet size", udpPacketSize);
    cmd.Parse(argc, argv);

    // Create four nodes.
    NodeContainer nodes;
    nodes.Create(4);

    // Node 0: TCP client
    // Node 1: UDP client
    // Node 2: Router
    // Node 3: Server

    PointToPointHelper p2p;
    p2p.SetDeviceAttribute("DataRate", StringValue("5Mbps"));
    p2p.SetChannelAttribute("Delay", StringValue("2ms"));

    NetDeviceContainer tcpLink = p2p.Install(nodes.Get(0), nodes.Get(2));
    NetDeviceContainer udpLink = p2p.Install(nodes.Get(1), nodes.Get(2));
    NetDeviceContainer serverLink = p2p.Install(nodes.Get(2), nodes.Get(3));

    InternetStackHelper internet;
    internet.Install(nodes);

    Ipv4AddressHelper address;

    address.SetBase("10.1.1.0", "255.255.255.0");
    address.Assign(tcpLink);

    address.SetBase("10.1.2.0", "255.255.255.0");
    address.Assign(udpLink);

    address.SetBase("10.1.3.0", "255.255.255.0");
    Ipv4InterfaceContainer serverInterfaces = address.Assign(serverLink);

    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    // TCP server.
    uint16_t tcpPort = 5000;
    Address tcpAddress(
        InetSocketAddress(serverInterfaces.GetAddress(1), tcpPort));

    PacketSinkHelper tcpSink(
        "ns3::TcpSocketFactory", tcpAddress);

    ApplicationContainer tcpServer = tcpSink.Install(nodes.Get(3));
    tcpServer.Start(Seconds(1.0));
    tcpServer.Stop(Seconds(11.0));

    // TCP client.
    BulkSendHelper tcpClient(
        "ns3::TcpSocketFactory", tcpAddress);

    tcpClient.SetAttribute("MaxBytes", UintegerValue(0));
    tcpClient.SetAttribute("SendSize", UintegerValue(tcpPacketSize));

    ApplicationContainer tcpApp = tcpClient.Install(nodes.Get(0));
    tcpApp.Start(Seconds(2.0));
    tcpApp.Stop(Seconds(10.0));

    // UDP server.
    uint16_t udpPort = 6000;
    Address udpAddress(
        InetSocketAddress(serverInterfaces.GetAddress(1), udpPort));

    PacketSinkHelper udpSink(
        "ns3::UdpSocketFactory", udpAddress);

    ApplicationContainer udpServer = udpSink.Install(nodes.Get(3));
    udpServer.Start(Seconds(1.0));
    udpServer.Stop(Seconds(11.0));

    // UDP client.
    OnOffHelper udpClient(
        "ns3::UdpSocketFactory", udpAddress);

    udpClient.SetAttribute("DataRate", StringValue("1Mbps"));
    udpClient.SetAttribute("PacketSize", UintegerValue(udpPacketSize));
    udpClient.SetAttribute(
        "OnTime",
        StringValue("ns3::ConstantRandomVariable[Constant=1]"));
    udpClient.SetAttribute(
        "OffTime",
        StringValue("ns3::ConstantRandomVariable[Constant=0]"));

    ApplicationContainer udpApp = udpClient.Install(nodes.Get(1));
    udpApp.Start(Seconds(2.0));
    udpApp.Stop(Seconds(10.0));

    // FlowMonitor.
    FlowMonitorHelper flowHelper;
    Ptr<FlowMonitor> monitor = flowHelper.InstallAll();

    Simulator::Stop(Seconds(12.0));
    Simulator::Run();

    monitor->CheckForLostPackets();

    monitor->SerializeToXmlFile(
        "network-defense-baseline.flowmon", true, true);

    // Export actual FlowMonitor measurements to CSV.
    Ptr<Ipv4FlowClassifier> classifier =
        DynamicCast<Ipv4FlowClassifier>(flowHelper.GetClassifier());

    std::ofstream csv("network-defense-baseline.csv");

    csv << "scenario,flow_id,source,destination,protocol,"
           "source_port,destination_port,tx_packets,rx_packets,"
           "lost_packets,tx_bytes,rx_bytes,throughput_mbps,"
           "mean_delay_ms,packet_loss_percent\n";

    auto stats = monitor->GetFlowStats();

    for (const auto& entry : stats)
    {
        uint32_t flowId = entry.first;
        const auto& flow = entry.second;

        Ipv4FlowClassifier::FiveTuple tuple =
            classifier->FindFlow(flowId);

        std::string protocol =
            (tuple.protocol == 6) ? "TCP" :
            (tuple.protocol == 17) ? "UDP" : "OTHER";

        double duration =
            (flow.timeLastRxPacket -
             flow.timeFirstRxPacket).GetSeconds();

        double throughputMbps = 0.0;
        if (flow.rxPackets > 0 && duration > 0)
        {
            throughputMbps =
                (flow.rxBytes * 8.0) /
                (duration * 1000000.0);
        }

        double meanDelayMs = 0.0;
        if (flow.rxPackets > 0)
        {
            meanDelayMs =
                (flow.delaySum.GetSeconds() /
                 flow.rxPackets) * 1000.0;
        }

        double lossPercent = 0.0;
        if (flow.txPackets > 0)
        {
            lossPercent =
                (static_cast<double>(flow.lostPackets) /
                 flow.txPackets) * 100.0;
        }

        csv << "NORMAL,"
            << flowId << ","
            << tuple.sourceAddress << ","
            << tuple.destinationAddress << ","
            << protocol << ","
            << tuple.sourcePort << ","
            << tuple.destinationPort << ","
            << flow.txPackets << ","
            << flow.rxPackets << ","
            << flow.lostPackets << ","
            << flow.txBytes << ","
            << flow.rxBytes << ","
            << std::fixed << std::setprecision(6)
            << throughputMbps << ","
            << meanDelayMs << ","
            << lossPercent << "\n";
    }

    csv.close();

    std::cout << "\n=== Network Defense Baseline ===\n";
    std::cout << "Nodes: " << nodes.GetN() << "\n";
    std::cout << "Measured flows: " << stats.size() << "\n";
    std::cout << "CSV: network-defense-baseline.csv\n";
    std::cout << "XML: network-defense-baseline.flowmon\n";

    Simulator::Destroy();

    return 0;
}


