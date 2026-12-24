

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/flow-monitor-module.h"
#include "ns3/internet-apps-module.h"
#include "ns3/netanim-module.h"
#include "ns3/mobility-module.h"

#include <fstream>
#include <iomanip>
#include <string>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("NetworkDefenseAttacks");
static Ping::PingReport g_icmpReport;
static bool g_icmpReportReceived = false;

static void
IcmpReportCallback(const Ping::PingReport& report)
{
    g_icmpReport = report;
    g_icmpReportReceived = true;
}
int main(int argc, char* argv[])
{
    const std::string scenario = "COMBINED";

    // Create nodes.
    NodeContainer nodes;
    nodes.Create(4);

    // Node 0: TCP client / scan client
    // Node 1: UDP client / ICMP client
    // Node 2: Router
    // Node 3: Server

    PointToPointHelper p2p;
    p2p.SetDeviceAttribute("DataRate", StringValue("5Mbps"));
    p2p.SetChannelAttribute("Delay", StringValue("2ms"));

    NetDeviceContainer tcpLink =
        p2p.Install(nodes.Get(0), nodes.Get(2));

    NetDeviceContainer udpLink =
        p2p.Install(nodes.Get(1), nodes.Get(2));

    NetDeviceContainer serverLink =
        p2p.Install(nodes.Get(2), nodes.Get(3));

    InternetStackHelper internet;
    internet.Install(nodes);

    Ipv4AddressHelper address;

    address.SetBase("10.1.1.0", "255.255.255.0");
    address.Assign(tcpLink);

    address.SetBase("10.1.2.0", "255.255.255.0");
    address.Assign(udpLink);

    address.SetBase("10.1.3.0", "255.255.255.0");
    Ipv4InterfaceContainer serverInterfaces =
        address.Assign(serverLink);

    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    // Install TCP and UDP sinks on the server.
    uint16_t tcpPort = 5000;
    uint16_t udpPort = 6000;
    uint16_t udpFloodPort = 6001;

    Address tcpAddress(
        InetSocketAddress(serverInterfaces.GetAddress(1), tcpPort));

    Address udpAddress(
        InetSocketAddress(serverInterfaces.GetAddress(1), udpPort));

    Address udpFloodAddress(
        InetSocketAddress(serverInterfaces.GetAddress(1), udpFloodPort));

    PacketSinkHelper tcpSink(
        "ns3::TcpSocketFactory", tcpAddress);

    PacketSinkHelper udpSink(
        "ns3::UdpSocketFactory", udpAddress);

    PacketSinkHelper udpFloodSink(
        "ns3::UdpSocketFactory", udpFloodAddress);

    ApplicationContainer tcpServer =
        tcpSink.Install(nodes.Get(3));

    ApplicationContainer udpServer =
        udpSink.Install(nodes.Get(3));

    ApplicationContainer udpFloodServer =
        udpFloodSink.Install(nodes.Get(3));

    tcpServer.Start(Seconds(0.5));
    udpServer.Start(Seconds(0.5));
    udpFloodServer.Start(Seconds(0.5));

    tcpServer.Stop(Seconds(11.0));
    udpServer.Stop(Seconds(11.0));
    udpFloodServer.Stop(Seconds(11.0));

    // Install stationary mobility models for NetAnim node positions.
    MobilityHelper mobility;
    mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    mobility.Install(nodes);

    // Set node positions before NetAnim records the initial topology.
    AnimationInterface::SetConstantPosition(nodes.Get(0), 1.0, 3.0);
    AnimationInterface::SetConstantPosition(nodes.Get(1), 1.0, 1.0);
    AnimationInterface::SetConstantPosition(nodes.Get(2), 4.0, 2.0);
    AnimationInterface::SetConstantPosition(nodes.Get(3), 7.0, 2.0);

    // Create the animation after assigning node positions.
    AnimationInterface animation(
        "network-defense-" + scenario + "-animation.xml");

    animation.UpdateNodeDescription(nodes.Get(0), "TCP Client");
    animation.UpdateNodeDescription(nodes.Get(1), "UDP / ICMP Client");
    animation.UpdateNodeDescription(nodes.Get(2), "Router");
    animation.UpdateNodeDescription(nodes.Get(3), "Server");

    animation.UpdateNodeColor(nodes.Get(0), 40, 120, 220);
    animation.UpdateNodeColor(nodes.Get(1), 40, 170, 100);
    animation.UpdateNodeColor(nodes.Get(2), 230, 170, 40);
    animation.UpdateNodeColor(nodes.Get(3), 200, 70, 70);

    animation.EnablePacketMetadata(true);
    animation.SetStartTime(Seconds(0.0));
    animation.SetStopTime(Seconds(12.0));


    // =========================================================
    // COMBINED TRAFFIC: All normal traffic and attack patterns
    // run concurrently in this single simulation.
    // =========================================================

    // 1. Normal TCP traffic.
    BulkSendHelper normalTcp(
        "ns3::TcpSocketFactory", tcpAddress);

    normalTcp.SetAttribute("MaxBytes", UintegerValue(0));
    normalTcp.SetAttribute("SendSize", UintegerValue(1024));

    ApplicationContainer normalTcpApp =
        normalTcp.Install(nodes.Get(0));

    normalTcpApp.Start(Seconds(2.0));
    normalTcpApp.Stop(Seconds(10.0));

    // 2. Normal UDP traffic.
    OnOffHelper normalUdp(
        "ns3::UdpSocketFactory", udpAddress);

    normalUdp.SetAttribute("DataRate", StringValue("1Mbps"));
    normalUdp.SetAttribute("PacketSize", UintegerValue(1024));
    normalUdp.SetAttribute(
        "OnTime",
        StringValue("ns3::ConstantRandomVariable[Constant=1]"));
    normalUdp.SetAttribute(
        "OffTime",
        StringValue("ns3::ConstantRandomVariable[Constant=0]"));

    ApplicationContainer normalUdpApp =
        normalUdp.Install(nodes.Get(1));

    normalUdpApp.Start(Seconds(2.0));
    normalUdpApp.Stop(Seconds(10.0));

    // 3. UDP Flood: controlled high-rate UDP traffic.
    OnOffHelper udpFlood(
        "ns3::UdpSocketFactory", udpFloodAddress);

    udpFlood.SetAttribute("DataRate", StringValue("2Mbps"));
    udpFlood.SetAttribute("PacketSize", UintegerValue(1024));
    udpFlood.SetAttribute(
        "OnTime",
        StringValue("ns3::ConstantRandomVariable[Constant=1]"));
    udpFlood.SetAttribute(
        "OffTime",
        StringValue("ns3::ConstantRandomVariable[Constant=0]"));

    ApplicationContainer udpFloodApp =
        udpFlood.Install(nodes.Get(1));

    udpFloodApp.Start(Seconds(3.0));
    udpFloodApp.Stop(Seconds(9.0));

    // 4. ICMP Flood: repeated ICMP Echo Requests.
    PingHelper ping(serverInterfaces.GetAddress(1));

    ping.SetAttribute("Interval", TimeValue(MilliSeconds(10)));
    ping.SetAttribute("Size", UintegerValue(1024));
    ping.SetAttribute("Count", UintegerValue(600));

    ApplicationContainer pingApp =
        ping.Install(nodes.Get(1));

    pingApp.Get(0)->TraceConnectWithoutContext(
        "Report", MakeCallback(&IcmpReportCallback));

    pingApp.Start(Seconds(3.0));
    pingApp.Stop(Seconds(9.0));

    // 5. Repeated short TCP connection attempts.
    for (uint32_t i = 0; i < 20; ++i)
    {
        BulkSendHelper tcpAttempt(
            "ns3::TcpSocketFactory", tcpAddress);

        tcpAttempt.SetAttribute("MaxBytes", UintegerValue(1));

        ApplicationContainer attemptApp =
            tcpAttempt.Install(nodes.Get(0));

        attemptApp.Start(Seconds(3.0 + i * 0.1));
        attemptApp.Stop(Seconds(8.5));
    }

    // 6. Port-scanning pattern across TCP ports 5000-5019.
    for (uint16_t port = 5000; port < 5020; ++port)
    {
        Address scanAddress(
            InetSocketAddress(serverInterfaces.GetAddress(1), port));

        BulkSendHelper scanClient(
            "ns3::TcpSocketFactory", scanAddress);

        scanClient.SetAttribute("MaxBytes", UintegerValue(1));

        ApplicationContainer scanApp =
            scanClient.Install(nodes.Get(0));

        scanApp.Start(
            Seconds(3.0 + (port - 5000) * 0.15));

        scanApp.Stop(Seconds(8.5));
    }

    // Install FlowMonitor.
    FlowMonitorHelper flowHelper;
    Ptr<FlowMonitor> monitor = flowHelper.InstallAll();

    Simulator::Stop(Seconds(12.0));
    Simulator::Run();

    monitor->CheckForLostPackets();

    std::string csvName =
        "network-defense-visual-" + scenario + ".csv";

    std::string xmlName =
        "network-defense-visual-" + scenario + ".flowmon";

    monitor->SerializeToXmlFile(xmlName, true, true);

    Ptr<Ipv4FlowClassifier> classifier =
        DynamicCast<Ipv4FlowClassifier>(
            flowHelper.GetClassifier());

    std::ofstream csv(csvName);

    csv << "scenario,flow_id,source,destination,protocol,"
           "source_port,destination_port,tx_packets,rx_packets,"
           "lost_packets,tx_bytes,rx_bytes,throughput_mbps,"
           "mean_delay_ms,packet_loss_percent\n";

    auto stats = monitor->GetFlowStats();

    for (const auto& entry : stats)
    {
        uint32_t flowId = entry.first;
        const auto& flow = entry.second;

        auto tuple = classifier->FindFlow(flowId);

        std::string protocol =
            (tuple.protocol == 6) ? "TCP" :
            (tuple.protocol == 17) ? "UDP" :
            (tuple.protocol == 1) ? "ICMP" : "OTHER";

        double duration =
            (flow.timeLastRxPacket -
             flow.timeFirstRxPacket).GetSeconds();

        double throughput = 0.0;

        if (flow.rxPackets > 0 && duration > 0)
        {
            throughput =
                (flow.rxBytes * 8.0) /
                (duration * 1000000.0);
        }

        double meanDelay = 0.0;

        if (flow.rxPackets > 0)
        {
            meanDelay =
                (flow.delaySum.GetSeconds() /
                 flow.rxPackets) * 1000.0;
        }

        double packetLoss = 0.0;

        if (flow.txPackets > 0)
        {
            packetLoss =
                (static_cast<double>(flow.lostPackets) /
                 flow.txPackets) * 100.0;
        }

        csv << scenario << ","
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
            << throughput << ","
            << meanDelay << ","
            << packetLoss << "\n";
    }
        


                    
            
    
// Export ICMP summary measurements from PingReport.
    if (scenario == "COMBINED" && g_icmpReportReceived)
    {
        uint32_t txPackets = g_icmpReport.m_transmitted;
        uint32_t rxPackets = g_icmpReport.m_received;

        uint32_t lostPackets =
            (txPackets > rxPackets) ? txPackets - rxPackets : 0;

        double packetLoss = 0.0;

        if (txPackets > 0)
        {
            packetLoss =
                (static_cast<double>(lostPackets) /
                 txPackets) * 100.0;
        }

        // 1024-byte payload + 8-byte ICMP header + 20-byte IPv4 header.
        const uint64_t icmpPacketBytes = 1024 + 8 + 20;

        uint64_t txBytes = txPackets * icmpPacketBytes;
        uint64_t rxBytes = rxPackets * icmpPacketBytes;

        double duration = g_icmpReport.m_duration.GetSeconds();
        double throughput = 0.0;

        if (duration > 0)
        {
            throughput =
                (rxBytes * 8.0) / (duration * 1000000.0);
        }

        Ipv4Address sourceAddress =
            nodes.Get(1)->GetObject<Ipv4>()->GetAddress(1, 0).GetLocal();

        Ipv4Address destinationAddress =
            serverInterfaces.GetAddress(1);

        csv << scenario << ","
            << 0 << ","
            << sourceAddress << ","
            << destinationAddress << ","
            << "ICMP" << ","
            << 0 << ","
            << 0 << ","
            << txPackets << ","
            << rxPackets << ","
            << lostPackets << ","
            << txBytes << ","
            << rxBytes << ","
            << std::fixed << std::setprecision(6)
            << throughput << ","
            << g_icmpReport.m_rttAvg << ","
            << packetLoss << "\n";
    }

    csv.close();

    std::cout << "\n=== Network Defense Experiment ===\n";
    std::cout << "Scenario: " << scenario << "\n";
    std::cout << "Nodes: " << nodes.GetN() << "\n";
    std::cout << "Measured flows: " << stats.size() << "\n";
    std::cout << "CSV: " << csvName << "\n";
    std::cout << "XML: " << xmlName << "\n";

    Simulator::Destroy();

    return 0;
}
