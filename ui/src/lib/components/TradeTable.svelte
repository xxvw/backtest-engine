<script lang="ts">
  import { createEventDispatcher } from 'svelte';
  import type { TradeRecord } from '../types';
  import { formatMoney, formatPips, formatDate } from '../utils';

  export let trades: TradeRecord[];
  export let selectedTradeId: number | null = null;

  const dispatch = createEventDispatcher<{ select: TradeRecord | null }>();

  const PAGE_SIZE = 50;

  type SortKey = keyof TradeRecord;
  type SortDir = 'asc' | 'desc';
  type SideFilter = 'ALL' | 'BUY' | 'SELL';
  type PnlFilter = 'ALL' | 'WIN' | 'LOSS';

  let sortKey: SortKey = 'id';
  let sortDir: SortDir = 'asc';
  let sideFilter: SideFilter = 'ALL';
  let pnlFilter: PnlFilter = 'ALL';
  let page = 0;

  function handleRowClick(trade: TradeRecord) {
    if (selectedTradeId === trade.id) {
      // 同じ行を再クリックで選択解除
      dispatch('select', null);
    } else {
      dispatch('select', trade);
    }
  }

  $: filtered = trades.filter((t) => {
    if (sideFilter !== 'ALL' && t.side !== sideFilter) return false;
    if (pnlFilter === 'WIN' && t.pnl <= 0) return false;
    if (pnlFilter === 'LOSS' && t.pnl >= 0) return false;
    return true;
  });

  $: sorted = [...filtered].sort((a, b) => {
    const av = a[sortKey];
    const bv = b[sortKey];
    const cmp = av < bv ? -1 : av > bv ? 1 : 0;
    return sortDir === 'asc' ? cmp : -cmp;
  });

  $: totalPages = Math.ceil(sorted.length / PAGE_SIZE);
  $: paged = sorted.slice(page * PAGE_SIZE, (page + 1) * PAGE_SIZE);

  function setSort(key: SortKey) {
    if (sortKey === key) {
      sortDir = sortDir === 'asc' ? 'desc' : 'asc';
    } else {
      sortKey = key;
      sortDir = 'asc';
    }
    page = 0;
  }

  function setSideFilter(f: SideFilter) {
    sideFilter = f;
    page = 0;
  }

  function setPnlFilter(f: PnlFilter) {
    pnlFilter = f;
    page = 0;
  }

  function sortIcon(key: SortKey): string {
    if (sortKey !== key) return '⇅';
    return sortDir === 'asc' ? '↑' : '↓';
  }
</script>

<div class="card">
  <div class="header-row">
    <h2 class="card-title">取引一覧</h2>
    <span class="count">{filtered.length} 件</span>
  </div>

  <div class="filters">
    <div class="filter-group">
      <span class="filter-label">Side:</span>
      {#each ['ALL', 'BUY', 'SELL'] as f}
        <button
          class="filter-btn"
          class:active={sideFilter === f}
          on:click={() => setSideFilter(f as SideFilter)}
        >{f}</button>
      {/each}
    </div>
    <div class="filter-group">
      <span class="filter-label">PnL:</span>
      {#each ['ALL', 'WIN', 'LOSS'] as f}
        <button
          class="filter-btn"
          class:active={pnlFilter === f}
          on:click={() => setPnlFilter(f as PnlFilter)}
        >{f}</button>
      {/each}
    </div>
  </div>

  <div class="table-wrap">
    <table>
      <thead>
        <tr>
          <th on:click={() => setSort('id')}># {sortIcon('id')}</th>
          <th on:click={() => setSort('symbol')}>Symbol {sortIcon('symbol')}</th>
          <th on:click={() => setSort('side')}>Side {sortIcon('side')}</th>
          <th on:click={() => setSort('lot')}>Lot {sortIcon('lot')}</th>
          <th on:click={() => setSort('open_price')}>Open Price {sortIcon('open_price')}</th>
          <th on:click={() => setSort('close_price')}>Close Price {sortIcon('close_price')}</th>
          <th on:click={() => setSort('pnl')}>PnL {sortIcon('pnl')}</th>
          <th on:click={() => setSort('pips')}>Pips {sortIcon('pips')}</th>
          <th on:click={() => setSort('open_time')}>Open Time {sortIcon('open_time')}</th>
          <th on:click={() => setSort('close_time')}>Close Time {sortIcon('close_time')}</th>
        </tr>
      </thead>
      <tbody>
        {#each paged as trade}
          <tr
            class:selected={selectedTradeId === trade.id}
            on:click={() => handleRowClick(trade)}
            style="cursor:pointer"
          >
            <td>{trade.id}</td>
            <td>{trade.symbol}</td>
            <td>
              <span class="badge" class:buy={trade.side === 'BUY'} class:sell={trade.side === 'SELL'}>
                {trade.side}
              </span>
            </td>
            <td>{trade.lot.toFixed(2)}</td>
            <td>{trade.open_price.toFixed(5)}</td>
            <td>{trade.close_price.toFixed(5)}</td>
            <td class:profit={trade.pnl > 0} class:loss={trade.pnl < 0}>
              {formatMoney(trade.pnl)}
            </td>
            <td class:profit={trade.pips > 0} class:loss={trade.pips < 0}>
              {formatPips(trade.pips)}
            </td>
            <td>{formatDate(trade.open_time)}</td>
            <td>{formatDate(trade.close_time)}</td>
          </tr>
        {/each}
        {#if paged.length === 0}
          <tr>
            <td colspan="10" style="text-align:center;color:#64748b;padding:2rem;">
              データがありません
            </td>
          </tr>
        {/if}
      </tbody>
    </table>
  </div>

  {#if totalPages > 1}
    <div class="pagination">
      <button disabled={page === 0} on:click={() => page--}>← 前へ</button>
      <span>{page + 1} / {totalPages}</span>
      <button disabled={page >= totalPages - 1} on:click={() => page++}>次へ →</button>
    </div>
  {/if}
</div>

<style>
  .card {
    background: #1a1a1a;
    border: 1px solid #2a2a2a;
    border-radius: 12px;
    padding: 1.5rem;
    overflow: hidden;
  }

  .header-row {
    display: flex;
    align-items: center;
    gap: 1rem;
    margin-bottom: 1rem;
  }

  .card-title {
    font-size: 1rem;
    font-weight: 600;
    color: #00b4d8;
    margin: 0;
    text-transform: uppercase;
    letter-spacing: 0.05em;
  }

  .count {
    font-size: 0.8rem;
    color: #64748b;
  }

  .filters {
    display: flex;
    gap: 1.5rem;
    margin-bottom: 1rem;
    flex-wrap: wrap;
  }

  .filter-group {
    display: flex;
    align-items: center;
    gap: 0.4rem;
  }

  .filter-label {
    font-size: 0.8rem;
    color: #64748b;
  }

  .filter-btn {
    padding: 0.2rem 0.6rem;
    border: 1px solid #2a2a2a;
    border-radius: 4px;
    background: #0f0f0f;
    color: #94a3b8;
    font-size: 0.8rem;
    cursor: pointer;
    transition: all 0.15s;
  }

  .filter-btn:hover {
    border-color: #00b4d8;
    color: #00b4d8;
  }

  .filter-btn.active {
    background: rgba(0, 180, 216, 0.15);
    border-color: #00b4d8;
    color: #00b4d8;
  }

  .table-wrap {
    overflow-x: auto;
  }

  table {
    width: 100%;
    border-collapse: collapse;
    font-size: 0.875rem;
  }

  thead th {
    padding: 0.6rem 0.75rem;
    text-align: left;
    color: #64748b;
    font-weight: 500;
    font-size: 0.75rem;
    text-transform: uppercase;
    letter-spacing: 0.04em;
    border-bottom: 1px solid #2a2a2a;
    cursor: pointer;
    white-space: nowrap;
    user-select: none;
  }

  thead th:hover {
    color: #00b4d8;
  }

  tbody tr {
    border-bottom: 1px solid #1e1e1e;
    transition: background 0.1s;
  }

  tbody tr:hover {
    background: rgba(255, 255, 255, 0.03);
  }

  tbody tr.selected {
    background: rgba(0, 180, 216, 0.1);
    border-left: 3px solid #00b4d8;
  }

  tbody tr.selected:hover {
    background: rgba(0, 180, 216, 0.15);
  }

  tbody td {
    padding: 0.5rem 0.75rem;
    color: #e2e8f0;
    white-space: nowrap;
    font-variant-numeric: tabular-nums;
  }

  .profit {
    color: #22c55e !important;
  }

  .loss {
    color: #ef4444 !important;
  }

  .badge {
    display: inline-block;
    padding: 0.15rem 0.45rem;
    border-radius: 4px;
    font-size: 0.75rem;
    font-weight: 600;
  }

  .badge.buy {
    background: rgba(59, 130, 246, 0.2);
    color: #60a5fa;
    border: 1px solid rgba(59, 130, 246, 0.3);
  }

  .badge.sell {
    background: rgba(239, 68, 68, 0.2);
    color: #f87171;
    border: 1px solid rgba(239, 68, 68, 0.3);
  }

  .pagination {
    display: flex;
    align-items: center;
    justify-content: center;
    gap: 1rem;
    margin-top: 1rem;
  }

  .pagination button {
    padding: 0.3rem 0.75rem;
    border: 1px solid #2a2a2a;
    border-radius: 4px;
    background: #0f0f0f;
    color: #94a3b8;
    cursor: pointer;
    font-size: 0.875rem;
    transition: all 0.15s;
  }

  .pagination button:hover:not(:disabled) {
    border-color: #00b4d8;
    color: #00b4d8;
  }

  .pagination button:disabled {
    opacity: 0.3;
    cursor: not-allowed;
  }

  .pagination span {
    color: #64748b;
    font-size: 0.875rem;
  }
</style>
