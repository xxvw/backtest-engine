<script lang="ts">
  import { onMount, onDestroy } from 'svelte';
  import type { EquityPoint } from '../types';
  import { calcDrawdownSeries, formatDate, formatPct } from '../utils';

  export let equityCurve: EquityPoint[];

  let canvas: HTMLCanvasElement;
  let chart: import('chart.js').Chart | null = null;

  $: ddSeries = calcDrawdownSeries(equityCurve);

  $: if (chart && ddSeries) {
    updateChart();
  }

  onMount(async () => {
    const {
      Chart,
      LineController,
      LineElement,
      PointElement,
      LinearScale,
      CategoryScale,
      Filler,
      Tooltip,
      Legend,
    } = await import('chart.js');

    Chart.register(LineController, LineElement, PointElement, LinearScale, CategoryScale, Filler, Tooltip, Legend);

    const ctx = canvas.getContext('2d')!;

    const gradient = ctx.createLinearGradient(0, 0, 0, canvas.offsetHeight || 300);
    gradient.addColorStop(0, 'rgba(239, 68, 68, 0.4)');
    gradient.addColorStop(1, 'rgba(239, 68, 68, 0.0)');

    chart = new Chart(ctx, {
      type: 'line',
      data: {
        labels: ddSeries.map((p) => formatDate(p.timestamp)),
        datasets: [
          {
            label: 'Drawdown',
            data: ddSeries.map((p) => p.drawdown * 100),
            borderColor: '#ef4444',
            borderWidth: 2,
            backgroundColor: gradient,
            fill: true,
            pointRadius: ddSeries.length > 500 ? 0 : 2,
            pointHoverRadius: 4,
            tension: 0.3,
          },
        ],
      },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        animation: { duration: 400 },
        interaction: {
          mode: 'index',
          intersect: false,
        },
        plugins: {
          legend: { display: false },
          tooltip: {
            backgroundColor: '#1a1a1a',
            borderColor: '#2a2a2a',
            borderWidth: 1,
            titleColor: '#94a3b8',
            bodyColor: '#e2e8f0',
            callbacks: {
              label: (ctx) => ` DD: ${ctx.parsed.y.toFixed(2)}%`,
            },
          },
        },
        scales: {
          x: {
            ticks: {
              color: '#64748b',
              maxTicksLimit: 8,
              maxRotation: 0,
            },
            grid: { color: '#1e1e1e' },
          },
          y: {
            ticks: {
              color: '#64748b',
              callback: (v) => `${Number(v).toFixed(1)}%`,
            },
            grid: { color: '#1e1e1e' },
          },
        },
      },
    });
  });

  function updateChart() {
    if (!chart) return;
    chart.data.labels = ddSeries.map((p) => formatDate(p.timestamp));
    chart.data.datasets[0].data = ddSeries.map((p) => p.drawdown * 100);
    chart.update();
  }

  onDestroy(() => {
    chart?.destroy();
  });
</script>

<div class="card">
  <h2 class="card-title">ドローダウン (Drawdown)</h2>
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
    color: #ef4444;
    margin: 0 0 1.25rem;
    text-transform: uppercase;
    letter-spacing: 0.05em;
  }

  .chart-wrapper {
    position: relative;
    height: 300px;
  }
</style>
