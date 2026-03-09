<script lang="ts">
  import { onMount, onDestroy } from 'svelte';
  import type { WalkForwardPeriod } from '../types';
  import { formatPct, formatRatio, formatMoney } from '../utils';

  export let periods: WalkForwardPeriod[];

  let canvas: HTMLCanvasElement;
  let chart: import('chart.js').Chart | null = null;

  $: if (chart && periods) {
    updateChart();
  }

  onMount(async () => {
    const { Chart, BarController, BarElement, LinearScale, CategoryScale, Tooltip, Legend } =
      await import('chart.js');

    Chart.register(BarController, BarElement, LinearScale, CategoryScale, Tooltip, Legend);

    chart = new Chart(canvas, {
      type: 'bar',
      data: buildData(),
      options: {
        responsive: true,
        maintainAspectRatio: false,
        animation: { duration: 400 },
        plugins: {
          legend: { display: false },
          tooltip: {
            backgroundColor: '#1a1a1a',
            borderColor: '#2a2a2a',
            borderWidth: 1,
            titleColor: '#94a3b8',
            bodyColor: '#e2e8f0',
            callbacks: {
              title: (items) => `Period ${items[0].label}`,
              afterBody: (items) => {
                const idx = items[0].dataIndex;
                const p = periods[idx];
                return [
                  `Win Rate: ${formatPct(p.test_win_rate)}`,
                  `Profit Factor: ${formatRatio(p.test_profit_factor)}`,
                  `Max DD: ${formatPct(p.test_max_drawdown)}`,
                  `${p.test_start} → ${p.test_end}`,
                ];
              },
            },
          },
        },
        scales: {
          x: {
            ticks: { color: '#64748b' },
            grid: { color: '#1e1e1e' },
          },
          y: {
            ticks: {
              color: '#64748b',
              callback: (v) => formatMoney(Number(v)),
            },
            grid: { color: '#1e1e1e' },
          },
        },
      },
    });
  });

  function buildData() {
    return {
      labels: periods.map((p) => `P${p.period}`),
      datasets: [
        {
          label: 'Net Profit',
          data: periods.map((p) => p.test_net_profit),
          backgroundColor: periods.map((p) =>
            p.test_net_profit >= 0 ? 'rgba(34, 197, 94, 0.7)' : 'rgba(239, 68, 68, 0.7)'
          ),
          borderColor: periods.map((p) =>
            p.test_net_profit >= 0 ? '#22c55e' : '#ef4444'
          ),
          borderWidth: 1,
          borderRadius: 4,
        },
      ],
    };
  }

  function updateChart() {
    if (!chart) return;
    const data = buildData();
    chart.data.labels = data.labels;
    chart.data.datasets[0].data = data.datasets[0].data;
    (chart.data.datasets[0] as any).backgroundColor = data.datasets[0].backgroundColor;
    (chart.data.datasets[0] as any).borderColor = data.datasets[0].borderColor;
    chart.update();
  }

  onDestroy(() => {
    chart?.destroy();
  });
</script>

<div class="card">
  <h2 class="card-title">ウォークフォワード分析</h2>
  <div class="chart-wrapper">
    <canvas bind:this={canvas}></canvas>
  </div>
</div>

<style>
  .card {
    background: #1a1a1a;
    border: 1px solid #2a2a2a;
    border-radius: 12px;
    padding: 1.5rem;
  }

  .card-title {
    font-size: 1rem;
    font-weight: 600;
    color: #00b4d8;
    margin: 0 0 1.25rem;
    text-transform: uppercase;
    letter-spacing: 0.05em;
  }

  .chart-wrapper {
    position: relative;
    height: 280px;
  }
</style>
