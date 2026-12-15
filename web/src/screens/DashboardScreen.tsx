// Home screen: balance, this month at a glance, budgets, recent activity.
import type { Summary, TransactionView } from '../engine';
import { monthLabel } from '../dates';
import { Icon } from '../components/Icon';
import { BudgetCard, EmptyState, TransactionRow } from '../components/ui';

export function DashboardScreen({ summary, recent, onAdd, onNewBudget, goTo }: {
  summary: Summary;
  recent: TransactionView[];
  onAdd: (type: 'income' | 'expense') => void;
  onNewBudget: () => void;
  goTo: (tab: 'activity' | 'budgets' | 'projection') => void;
}) {
  const alerts = summary.budgets.filter((budget) => budget.isAlert);
  const budgetsOrdered = [...alerts, ...summary.budgets.filter((budget) => !budget.isAlert)];

  return (
    <div className="screen">
      <header className="screen-header">
        <div>
          <h1>Budgy</h1>
          <p className="muted">Your budget buddy · {monthLabel(summary.month)}</p>
        </div>
      </header>

      <section className={`balance-card ${summary.balance.cents < 0 ? 'balance-negative' : ''}`} aria-label="Current balance">
        <span className="balance-label">Current balance</span>
        <strong className="balance-amount">{summary.balance.text}</strong>
        <span className="balance-note">
          Starting balance {summary.startingBalance.text} · {summary.transactionCount} {summary.transactionCount === 1 ? 'transaction' : 'transactions'}
        </span>
      </section>

      <div className="quick-actions">
        <button className="btn btn-primary" onClick={() => onAdd('expense')}><Icon name="expense" />Add expense</button>
        <button className="btn btn-outline" onClick={() => onAdd('income')}><Icon name="income" />Add income</button>
      </div>

      <section aria-labelledby="month-heading">
        <h2 id="month-heading" className="section-title">This month</h2>
        <div className="stats">
          <div className="card stat">
            <span className="stat-label"><span className="dot dot-income" aria-hidden="true" />Income</span>
            <strong>{summary.income.text}</strong>
          </div>
          <div className="card stat">
            <span className="stat-label"><span className="dot dot-expense" aria-hidden="true" />Expenses</span>
            <strong>{summary.expenses.text}</strong>
          </div>
          <div className="card stat stat-wide">
            <div>
              <span className="stat-label">{summary.budgetRemainingTotal.cents < 0 ? 'Over total budget' : 'Budget left'}</span>
              {summary.budgets.length === 0
                ? <strong className="muted">No budgets yet</strong>
                : <strong className={summary.budgetRemainingTotal.cents < 0 ? 'text-alert' : ''}>{summary.budgetRemainingTotal.text}</strong>}
              {summary.budgets.length > 0 && <span className="muted small">{summary.budgetSpentTotal.text} spent of {summary.budgetLimitTotal.text}</span>}
            </div>
          </div>
        </div>
      </section>

      <button className="card projection-link" onClick={() => goTo('projection')}>
        <Icon name="trend" />
        <span>
          <strong>Six-month projection</strong>
          <span className="muted small">Estimate your balance for the next six months</span>
        </span>
        <Icon name="right" />
      </button>

      {alerts.length > 0 && (
        <button className="alert-banner" onClick={() => goTo('budgets')}>
          <Icon name="alert" />
          <span>
            <strong>{alerts.length === 1 ? `${alerts[0].category} is at or over its limit` : `${alerts.length} budgets are at or over their limits`}</strong>
            <span className="small">Tap to review your budgets</span>
          </span>
          <Icon name="right" />
        </button>
      )}

      <div className="two-col">
        <section aria-labelledby="budgets-heading">
          <div className="row between">
            <h2 id="budgets-heading" className="section-title">Budgets</h2>
            <button className="link-btn" onClick={() => goTo('budgets')}>View budgets</button>
          </div>
          {summary.budgets.length === 0 ? (
            <EmptyState
              icon="wallet"
              title="No budgets yet"
              text="Set a monthly limit for a category, like Food, and Budgy will warn you when you reach it."
              action={<button className="btn btn-outline btn-small" onClick={onNewBudget}><Icon name="plus" />Set a budget</button>}
            />
          ) : (
            <div className="stack">
              {budgetsOrdered.slice(0, 4).map((budget) => <BudgetCard key={budget.category} budget={budget} compact />)}
            </div>
          )}
        </section>

        <section aria-labelledby="recent-heading">
          <div className="row between">
            <h2 id="recent-heading" className="section-title">Recent activity</h2>
            <button className="link-btn" onClick={() => goTo('activity')}>View transactions</button>
          </div>
          {recent.length === 0 ? (
            <EmptyState icon="list" title="No transactions yet" text="Add your first income or expense to see it here." />
          ) : (
            <ul className="card tx-list">
              {recent.map((item) => <TransactionRow key={item.index} item={item} />)}
            </ul>
          )}
        </section>
      </div>
    </div>
  );
}
