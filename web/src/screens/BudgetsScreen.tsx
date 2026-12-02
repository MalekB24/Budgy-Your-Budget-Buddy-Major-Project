// Category budgets for a selected month.
import { useMemo, useState } from 'react';
import type { Engine } from '../engine';
import { currentMonth, monthLabel, shiftMonth } from '../dates';
import { Icon } from '../components/Icon';
import { BudgetCard, EmptyState, MonthPicker } from '../components/ui';

export function BudgetsScreen({ engine, version, onNew, onEdit, onRemove }: {
  engine: Engine;
  version: number;
  onNew: () => void;
  onEdit: (category: string, limitInput: string) => void;
  onRemove: (category: string) => void;
}) {
  const [month, setMonth] = useState(currentMonth());
  const summary = useMemo(() => engine.summary(month), [engine, version, month]);

  return (
    <div className="screen">
      <header className="screen-header">
        <div>
          <h1>Budgets</h1>
          <p className="muted">Monthly limits repeat every month</p>
        </div>
        <button className="btn btn-primary btn-small" onClick={onNew}><Icon name="plus" />New</button>
      </header>

      <MonthPicker
        label={monthLabel(month)}
        onPrevious={() => setMonth(shiftMonth(month, -1))}
        onNext={() => setMonth(shiftMonth(month, 1))}
        note={summary.budgets.length === 0 ? undefined
          : summary.alertCount > 0
            ? `${summary.alertCount} ${summary.alertCount === 1 ? 'budget needs' : 'budgets need'} attention`
            : 'All budgets within limits'}
        noteTone={summary.alertCount > 0 ? 'alert' : 'muted'}
      />

      {summary.budgets.length > 0 && (
        <div className="card budget-total">
          <div><span className="muted small">Total limit</span><strong>{summary.budgetLimitTotal.text}</strong></div>
          <div><span className="muted small">Spent</span><strong>{summary.budgetSpentTotal.text}</strong></div>
          <div>
            <span className="muted small">{summary.budgetRemainingTotal.cents < 0 ? 'Over' : 'Left'}</span>
            <strong className={summary.budgetRemainingTotal.cents < 0 ? 'text-alert' : ''}>{summary.budgetRemainingTotal.text}</strong>
          </div>
        </div>
      )}

      {summary.budgets.length === 0 ? (
        <EmptyState
          icon="wallet"
          title="No budgets yet"
          text="Pick a category and a monthly limit. Budgy adds up that month's expenses (never income) and warns you when you reach the limit."
          action={<button className="btn btn-primary btn-small" onClick={onNew}><Icon name="plus" />Create a budget</button>}
        />
      ) : (
        <div className="grid-cards">
          {summary.budgets.map((budget) => (
            <BudgetCard
              key={budget.category}
              budget={budget}
              onEdit={() => onEdit(budget.category, budget.limitInput)}
              onRemove={() => onRemove(budget.category)}
            />
          ))}
        </div>
      )}
    </div>
  );
}
