import pandas as pd
import matplotlib.pyplot as plt

def main():
    aqms = ['DropTail', 'RED', 'CoDel']
    data = []

    for aqm in aqms:
        df = pd.read_csv(f'results-{aqm}.csv')

        # Filter TCP and UDP flows
        tcp = df[df['Protocol'] == 'TCP']
        udp = df[df['Protocol'] == 'UDP']

        # Take the first row of each (we have only one per flow)
        tcp_tp = tcp['Throughput_kbps'].values[0] if not tcp.empty else 0
        udp_delay = udp['MeanDelay_ms'].values[0] if not udp.empty else 0
        udp_loss = udp['LossRate'].values[0] if not udp.empty else 0

        data.append({
            'AQM': aqm,
            'TCP Throughput (kbps)': tcp_tp,
            'UDP Mean Delay (ms)': udp_delay,
            'UDP Loss Rate': udp_loss
        })

    summary = pd.DataFrame(data)
    print(summary)

    # --- Plot 1: TCP Throughput ---
    plt.figure()
    plt.bar(summary['AQM'], summary['TCP Throughput (kbps)'], color='skyblue')
    plt.title('TCP Bulk Throughput')
    plt.ylabel('Throughput (kbps)')
    plt.savefig('tcp_throughput.png')
    plt.close()

    # --- Plot 2: UDP Delay ---
    plt.figure()
    plt.bar(summary['AQM'], summary['UDP Mean Delay (ms)'], color='salmon')
    plt.title('UDP Mean Delay')
    plt.ylabel('Delay (ms)')
    plt.savefig('udp_delay.png')
    plt.close()

    # --- Plot 3: UDP Loss Rate ---
    plt.figure()
    plt.bar(summary['AQM'], summary['UDP Loss Rate'], color='lightgreen')
    plt.title('UDP Packet Loss Rate')
    plt.ylabel('Loss Rate')
    plt.savefig('udp_loss.png')
    plt.close()

    print("Plots saved: tcp_throughput.png, udp_delay.png, udp_loss.png")

if __name__ == '__main__':
    main()
