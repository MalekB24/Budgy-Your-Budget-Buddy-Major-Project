// Transaction history with month, category, and type filters.
import { useMemo, useState } from 'react';
import type { Engine, TypeFilter } from '../engine';
import { monthLabel } from '../dates';
import { Icon } from '../components/Icon';
import { EmptyState, TransactionRow } from '../components/ui';

export function TransactionsScreen({ engine, version, categories, onAdd, onDelete }: {
  engine: Engine;
  version: number;
  categories: string[];
  onAdd: () => void;
  onDelete: (index: number, description: string) => void;
}) {
  const [month, setMonth] = useState('');
  const [category, setCategory] = useState('');
  const [type, setType] = useState<TypeFilter>('all');

  // `version` changes after every save, so the list re-reads from C++.
  const months = useMemo(() => engine.months(), [engine, version]);
  const list = useMemo(() => engine.transactions(month, category, type), [engine, version, month, category, type]);
  const total = useMemo(() => engine.transactions('', '', 'all').items.length, [engine, version]);
  const filtered = month !== '' || category !== '' || type !== 'all';

  return (
    <div className="screen">
      <header className="screen-header">
        <div>
          <h1>Transactions</h1>
          <p className="muted">{total} {total === 1 ? 'entry' : 'entries'}</p>
        </div>
        <button className="btn btn-primary btn-small" onClick={onAdd}><Icon name="plus" />Add</button>
      </header>

      <div className="segmented" role="group" aria-label="Show">
        {(['all', 'income', 'expense'] as TypeFilter[]).map((key) => (
          <button key={key} className={type === key ? 'on' : ''} aria-pressed={type === key} onClick={() => setType(key)}>
            {key === 'all' ? 'All' : key === 'income' ? 'Income' : 'Expenses'}
          </button>
        ))}
      </div>

      <div className="filters">
        <label className="select-field">
          <span className="field-label">Month</span>
          <select value={month} onChange={(event) => setMonth(event.target.value)}>
            <option value="">All months</option>
            {months.map((m) => <option key={m} value={m}>{monthLabel(m)}</option>)}
          </select>
        </label>
        <label className="select-field">
          <span className="field-label">Category</span>
          <select value={category} onChange={(event) => setCategory(event.target.value)}>
            <option value="">All categories</option>
            {categories.map((c) => <option key={c} value={c}>{c}</option>)}
          </select>
        </label>
      </div>

      {list.items.length > 0 && (
        <div className="totals-bar" aria-live="polite">
          <span><span className="dot dot-income" aria-hidden="true" />In {list.income.text}</span>
          <span><span className="dot dot-expense" aria-hidden="true" />Out {list.expenses.text}</span>
        </div>
      )}

      {list.items.length === 0 ? (
        total === 0 ? (
          <EmptyState icon="list" title="No transactions yet" text="Tap Add to record your first income or expense."
            action={<button className="btn btn-primary btn-small" onClick={onAdd}><Icon name="plus" />Add transaction</button>} />
        ) : (
          <EmptyState icon="filter" title="Nothing matches" text="No transactions match these filters."
            action={filtered ? <button className="btn btn-outline btn-small" onClick={() => { setMonth(''); setCategory(''); setType('all'); }}>Clear filters</button> : undefined} />
        )
      ) : (
        <ul className="card tx-list">
          {list.items.map((item) => (
            <TransactionRow key={item.index} item={item} onDelete={() => onDelete(item.index, item.description)} />
          ))}
        </ul>
      )}
    </div>
  );
}
