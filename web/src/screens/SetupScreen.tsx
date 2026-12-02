// First-time setup: asks for the starting balance.
import { useState, type FormEvent } from 'react';
import { Icon } from '../components/Icon';

export function SetupScreen({ onStart, notice }: { onStart: (balance: string) => string; notice?: string }) {
  const [balance, setBalance] = useState('');
  const [error, setError] = useState('');

  const submit = (event: FormEvent) => {
    event.preventDefault();
    setError(onStart(balance));
  };

  return (
    <main className="setup">
      <div className="setup-inner">
        <div className="logo" aria-hidden="true"><Icon name="wallet" size={40} strokeWidth={2.2} /></div>
        <h1>Welcome to Budgy</h1>
        <p className="lead">Your budget buddy. Let's start with how much money you have right now.</p>

        {notice && <p className="callout callout-warning" role="alert"><Icon name="alert" size={18} /><span>{notice}</span></p>}

        <form className="card form" onSubmit={submit} noValidate>
          <label className="field">
            <span className="field-label">Starting balance</span>
            <span className="money-input large">
              <span aria-hidden="true">$</span>
              <input
                inputMode="decimal"
                autoComplete="off"
                placeholder="0.00"
                value={balance}
                onChange={(event) => setBalance(event.target.value)}
                aria-invalid={error !== ''}
                aria-describedby="setup-help"
              />
            </span>
            <span className="help" id="setup-help">The total in your account today. Leave it empty to start at $0.00. You can change it later in Settings.</span>
          </label>
          {error && <p className="field-error" role="alert">{error}</p>}
          <button className="btn btn-primary" type="submit"><Icon name="check" />Start budgeting</button>
          <button className="btn btn-ghost" type="button" onClick={() => setError(onStart('0'))}>Continue with $0.00</button>
        </form>

        <p className="privacy"><Icon name="lock" size={16} />Your data is stored only on this device. No bank login, no account, no cloud.</p>
      </div>
    </main>
  );
}
