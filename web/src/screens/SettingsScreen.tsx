// Starting balance and local data controls.
import { useEffect, useState, type FormEvent } from 'react';
import type { Summary } from '../engine';
import { Icon } from '../components/Icon';

export function SettingsScreen({ summary, onSaveBalance, onReset }: {
  summary: Summary;
  onSaveBalance: (balance: string) => Promise<string>;
  onReset: () => void;
}) {
  const [balance, setBalance] = useState(summary.startingBalanceInput);
  const [error, setError] = useState('');
  const changed = balance.trim() !== summary.startingBalanceInput;

  useEffect(() => setBalance(summary.startingBalanceInput), [summary.startingBalanceInput]);

  const submit = async (event: FormEvent) => {
    event.preventDefault();
    setError(await onSaveBalance(balance));
  };

  return (
    <div className="screen">
      <header className="screen-header"><div><h1>Settings</h1></div></header>

      <form className="card form" onSubmit={submit} noValidate>
        <h2 className="card-title">Starting balance</h2>
        <p className="muted small">
          Currently <strong className="ink">{summary.startingBalance.text}</strong>. Your current balance is always
          the starting balance plus income minus expenses, so changing this shifts your balance by the same amount.
        </p>
        <label className="field">
          <span className="field-label">New starting balance</span>
          <span className="money-input">
            <span aria-hidden="true">$</span>
            <input inputMode="decimal" autoComplete="off" value={balance}
              onChange={(event) => setBalance(event.target.value)} aria-invalid={error !== ''} />
          </span>
        </label>
        {error && <p className="field-error" role="alert">{error}</p>}
        <button className="btn btn-primary" type="submit" disabled={!changed}><Icon name="check" />Update starting balance</button>
      </form>

      <section className="card">
        <h2 className="card-title"><Icon name="lock" size={20} />Your data</h2>
        <p className="muted small">
          Budgy saves automatically after every change, in this browser's storage on this device. It works offline.
          There are no bank connections, accounts, or cloud sync.
        </p>
        <p className="muted small">
          Each browser keeps its own copy: data added in Safari stays in Safari, and the Home Screen app on iPhone
          keeps its own data separate from Safari tabs.
        </p>
      </section>

      <section className="card danger-zone">
        <h2 className="card-title">Reset all data</h2>
        <p className="muted small">Deletes your starting balance, every transaction, and every budget from this device. This cannot be undone.</p>
        <button className="btn btn-danger" onClick={onReset}><Icon name="trash" />Reset all data…</button>
      </section>

      <p className="footer-note">Budgy 1.0 · CIS 25 project · Budgeting engine written in C++ and compiled to WebAssembly</p>
    </div>
  );
}
