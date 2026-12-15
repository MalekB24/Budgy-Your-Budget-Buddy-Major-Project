// Six-month projection: the user enters expected monthly income and
// expenses, and the C++ SixMonthProjection class (through
// BudgyWebEngine::getSixMonthProjection) returns six month-end balances.
// This screen only displays them; it does no money math and saves nothing.
import { useEffect, useRef, useState, type FormEvent } from 'react';
import type { Engine, Projection } from '../engine';
import { currentMonth, monthLabel, shiftMonth } from '../dates';
import { Icon } from '../components/Icon';

export function ProjectionScreen({ engine, onBack }: { engine: Engine; onBack: () => void }) {
  const [income, setIncome] = useState('');
  const [expenses, setExpenses] = useState('');
  const [result, setResult] = useState<Projection | null>(null);
  const resultsRef = useRef<HTMLElement>(null);

  const submit = (event: FormEvent) => {
    event.preventDefault();
    setResult(engine.sixMonthProjection(income, expenses));
  };

  const invalid = (field: Projection['field']) => result?.field === field;
  const projection = result && !result.error ? result : null;
  const startMonth = currentMonth();

  // On a phone the results start below the form, so bring them into view.
  useEffect(() => {
    if (projection) resultsRef.current?.scrollIntoView({ behavior: 'smooth', block: 'start' });
  }, [result]);

  return (
    <div className="screen">
      <header className="screen-header">
        <div>
          <h1>Six-month projection</h1>
          <p className="muted">Estimates based on the amounts you enter</p>
        </div>
        <button className="btn btn-outline btn-small" onClick={onBack}><Icon name="left" />Home</button>
      </header>

      <form className="card form" onSubmit={submit} noValidate>
        <p className="muted small">
          Enter what you expect to earn and spend in a typical month. Budgy starts from your current balance and
          adds one month of income minus one month of expenses for each of the next six months.
        </p>
        <label className="field">
          <span className="field-label">Expected monthly income</span>
          <span className={`money-input ${invalid('income') ? 'invalid' : ''}`}>
            <span aria-hidden="true">$</span>
            <input inputMode="decimal" autoComplete="off" placeholder="0.00" value={income}
              onChange={(event) => setIncome(event.target.value)} aria-invalid={invalid('income')} />
          </span>
        </label>
        <label className="field">
          <span className="field-label">Expected monthly expenses</span>
          <span className={`money-input ${invalid('expenses') ? 'invalid' : ''}`}>
            <span aria-hidden="true">$</span>
            <input inputMode="decimal" autoComplete="off" placeholder="0.00" value={expenses}
              onChange={(event) => setExpenses(event.target.value)} aria-invalid={invalid('expenses')} />
          </span>
        </label>
        {result?.error && <p className="field-error" role="alert">{result.error}</p>}
        <button className="btn btn-primary" type="submit"><Icon name="trend" />Show estimate</button>
      </form>

      {projection && (
        <section aria-labelledby="estimate-heading" className="stack" ref={resultsRef}>
          <h2 id="estimate-heading" className="section-title">Estimated month-end balances</h2>
          <p className="callout callout-warning" role="note">
            <Icon name="info" size={18} />
            <span>
              These are estimates, not guarantees. They assume the same income and expenses every month and
              leave out one-off costs, so your real balance will be different.
            </span>
          </p>
          <div className="card projection-summary">
            <div><span className="muted small">Current balance</span><strong>{projection.currentBalance.text}</strong></div>
            <div>
              <span className="muted small">Change each month</span>
              <strong className={projection.monthlyChange.cents < 0 ? 'text-alert' : ''}>
                {projection.monthlyChange.cents > 0 ? '+' : ''}{projection.monthlyChange.text}
              </strong>
            </div>
          </div>
          <ol className="card projection-list">
            {projection.balances.map((balance, i) => (
              <li key={i} className="projection-row">
                <div className="projection-month">
                  <strong>Month {i + 1}</strong>
                  <span className="muted small">End of {monthLabel(shiftMonth(startMonth, i + 1))}</span>
                </div>
                <div className="projection-amount">
                  <strong className={balance.cents < 0 ? 'text-alert' : ''}>{balance.text}</strong>
                  <span className={`small ${balance.cents < 0 ? 'text-alert' : 'muted'}`}>
                    {balance.cents < 0 ? 'Estimate · below $0' : 'Estimate'}
                  </span>
                </div>
              </li>
            ))}
          </ol>
        </section>
      )}
    </div>
  );
}
