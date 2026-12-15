// App.tsx – loads the C++ engine and saved data, shows the right screen,
// and saves after every change.
import { useCallback, useEffect, useMemo, useState } from 'react';
import { Engine, type AddResult, type BudgetAlert } from './engine';
import { deleteAllData, keepDamagedCopy, loadSaveFile, requestPersistentStorage, writeSaveFile } from './storage';
import { currentMonth } from './dates';
import { Icon } from './components/Icon';
import { Dialog } from './components/ui';
import { AddTransactionSheet } from './components/AddTransactionSheet';
import { BudgetSheet } from './components/BudgetSheet';
import { SetupScreen } from './screens/SetupScreen';
import { DashboardScreen } from './screens/DashboardScreen';
import { TransactionsScreen } from './screens/TransactionsScreen';
import { BudgetsScreen } from './screens/BudgetsScreen';
import { SettingsScreen } from './screens/SettingsScreen';
import { ProjectionScreen } from './screens/ProjectionScreen';

type Tab = 'home' | 'activity' | 'budgets' | 'settings' | 'projection';
const TABS: { id: Tab; label: string; icon: string }[] = [
  { id: 'home', label: 'Home', icon: 'home' },
  { id: 'activity', label: 'Activity', icon: 'list' },
  { id: 'budgets', label: 'Budgets', icon: 'wallet' },
  { id: 'settings', label: 'Settings', icon: 'settings' },
];

// The current tab lives in the address (#/budgets) so the back button works.
// The projection screen (#/projection) is opened from Home, not the tab bar.
function tabFromHash(): Tab {
  const id = window.location.hash.replace('#/', '');
  if (id === 'projection') return 'projection';
  return (TABS.find((tab) => tab.id === id)?.id ?? 'home') as Tab;
}

type Sheet =
  | { kind: 'add'; type: 'income' | 'expense' }
  | { kind: 'budget'; category?: string; limit?: string }
  | null;

interface Confirm {
  title: string;
  message: string;
  action: string;
  run: () => void | Promise<void>;
}

function errorText(error: unknown): string {
  return error instanceof Error ? error.message : String(error);
}

export default function App() {
  const [engine, setEngine] = useState<Engine | null>(null);
  const [phase, setPhase] = useState<'loading' | 'setup' | 'ready' | 'fatal'>('loading');
  const [fatalError, setFatalError] = useState('');
  const [loadNotice, setLoadNotice] = useState('');
  const [saveError, setSaveError] = useState('');
  const [version, setVersion] = useState(0); // bumped after every change so views re-read C++
  const [tab, setTab] = useState<Tab>(tabFromHash());
  const [sheet, setSheet] = useState<Sheet>(null);
  const [alert, setAlert] = useState<BudgetAlert | null>(null);
  const [confirm, setConfirm] = useState<Confirm | null>(null);
  const [toast, setToast] = useState('');

  // ----- Startup: load the WebAssembly engine, then the saved data -----
  useEffect(() => {
    let cancelled = false;
    (async () => {
      let loaded: Engine;
      try {
        loaded = await Engine.load();
      } catch (error) {
        setFatalError(`Budgy's budgeting engine could not start (${errorText(error)}). Try reloading the page.`);
        setPhase('fatal');
        return;
      }
      void requestPersistentStorage();

      let text: string | null = null;
      try {
        text = await loadSaveFile();
      } catch (error) {
        setSaveError(`Budgy cannot use this browser's storage (${errorText(error)}). You can try the app, but changes will not be saved. Private browsing can cause this.`);
      }
      if (cancelled) return;
      setEngine(loaded);

      if (text === null) {
        setPhase('setup');
        return;
      }
      // C++ FileStorage checks every field. If anything is wrong, nothing is
      // loaded and the original text is kept as a backup.
      const problem = loaded.loadSavedText(text);
      if (problem) {
        await keepDamagedCopy(text).catch(() => undefined);
        setLoadNotice(`Your saved data could not be loaded: ${problem} A backup copy was kept on this device. Enter a starting balance to begin again.`);
        setPhase('setup');
        return;
      }
      setPhase('ready');
    })();
    return () => { cancelled = true; };
  }, []);

  useEffect(() => {
    const onHash = () => setTab(tabFromHash());
    window.addEventListener('hashchange', onHash);
    return () => window.removeEventListener('hashchange', onHash);
  }, []);

  useEffect(() => {
    if (!toast) return;
    const timer = window.setTimeout(() => setToast(''), 2400);
    return () => window.clearTimeout(timer);
  }, [toast]);

  const goTo = useCallback((next: Tab) => {
    window.location.hash = `#/${next}`;
    setTab(next);
    window.scrollTo({ top: 0 });
  }, []);

  // ----- Saving: C++ FileStorage writes the text; IndexedDB stores it -----
  const persist = useCallback(async (): Promise<boolean> => {
    if (!engine) return false;
    setVersion((v) => v + 1);
    const text = engine.savedText();
    if (!text) {
      setSaveError(`Budgy could not prepare your data for saving (${engine.lastStorageError()}). Your last save was kept.`);
      return false;
    }
    // Double-check the new save loads correctly before replacing the old one.
    const problem = engine.checkSavedText(text);
    if (problem) {
      setSaveError(`Budgy did not save because the data failed its checks (${problem}). Your last good save was kept.`);
      return false;
    }
    try {
      await writeSaveFile(text);
      setSaveError('');
      return true;
    } catch (error) {
      setSaveError(`Budgy could not save to this device (${errorText(error)}). Your latest changes are on screen but may be lost when you close the app.`);
      return false;
    }
  }, [engine]);

  const summary = useMemo(() => (engine && phase === 'ready' ? engine.summary(currentMonth()) : null), [engine, phase, version]);
  const recent = useMemo(() => (engine && phase === 'ready' ? engine.transactions('', '', 'all').items.slice(0, 5) : []), [engine, phase, version]);

  // ----- Actions -----
  const startFresh = (balance: string): string => {
    if (!engine) return 'Budgy is still loading.';
    const problem = engine.startFresh(balance);
    if (problem) return problem;
    setLoadNotice('');
    setPhase('ready');
    goTo('home');
    void persist();
    return '';
  };

  const saveTransaction = async (isIncome: boolean, amount: string, description: string, category: string, date: string): Promise<AddResult> => {
    const result = engine!.addTransaction(isIncome, amount, description, category, date);
    if (result.error) return result;
    await persist();
    setSheet(null);
    setToast(isIncome ? 'Income saved' : 'Expense saved');
    if (result.alert) setAlert(result.alert); // AlertSystem said the limit is reached or exceeded
    return result;
  };

  const saveBudget = async (category: string, limit: string): Promise<string> => {
    const problem = engine!.setBudget(category, limit);
    if (problem) return problem;
    await persist();
    setSheet(null);
    setToast(`${category.trim()} budget saved`);
    return '';
  };

  const saveStartingBalance = async (balance: string): Promise<string> => {
    const problem = engine!.setStartingBalance(balance);
    if (problem) return problem;
    await persist();
    setToast('Starting balance updated');
    return '';
  };

  const askDeleteTransaction = (index: number, description: string) => setConfirm({
    title: 'Delete this transaction?',
    message: `"${description}" will be removed and your balance recalculated.`,
    action: 'Delete',
    run: async () => {
      if (engine!.removeTransaction(index)) {
        await persist();
        setToast('Transaction deleted');
      }
    },
  });

  const askRemoveBudget = (category: string) => setConfirm({
    title: `Remove the ${category} budget?`,
    message: 'The monthly limit is removed. Your transactions are kept.',
    action: 'Remove',
    run: async () => {
      if (engine!.removeBudget(category)) {
        await persist();
        setToast('Budget removed');
      }
    },
  });

  const askReset = () => setConfirm({
    title: 'Reset all data?',
    message: `This permanently deletes your starting balance, all ${summary?.transactionCount ?? 0} transactions, and all budgets from this device. This cannot be undone.`,
    action: 'Delete everything',
    run: async () => {
      try {
        await deleteAllData();
      } catch (error) {
        setSaveError(`Budgy could not delete the saved data (${errorText(error)}). Nothing was changed.`);
        return;
      }
      engine!.reset();
      setVersion((v) => v + 1);
      setSaveError('');
      setPhase('setup');
      goTo('home');
    },
  });

  // ----- Rendering -----
  if (phase === 'loading') {
    return <div className="loading" role="status"><div className="logo"><Icon name="wallet" size={40} /></div><p>Loading Budgy…</p></div>;
  }
  if (phase === 'fatal') {
    return <div className="loading" role="alert"><p className="callout callout-exceeded"><Icon name="alert" /><span>{fatalError}</span></p></div>;
  }

  const banner = saveError && (
    <div className="save-error" role="alert">
      <Icon name="alert" size={18} />
      <span>{saveError}</span>
      {phase === 'ready' && <button className="link-btn" onClick={() => void persist()}>Try again</button>}
    </div>
  );

  if (phase === 'setup' || !summary || !engine) {
    return <>{banner}<SetupScreen onStart={startFresh} notice={loadNotice} /></>;
  }

  return (
    <div className="app">
      <nav className="sidebar" aria-label="Main">
        <div className="sidebar-brand"><span className="logo small"><Icon name="wallet" size={22} /></span><span>Budgy</span></div>
        <button className="btn btn-primary sidebar-add" onClick={() => setSheet({ kind: 'add', type: 'expense' })}>
          <Icon name="plus" />Add transaction
        </button>
        {TABS.map((item) => (
          <button key={item.id} className={`side-link ${tab === item.id ? 'on' : ''}`} onClick={() => goTo(item.id)}
            aria-current={tab === item.id ? 'page' : undefined}>
            <Icon name={item.icon} />
            {item.label}
            {item.id === 'budgets' && summary.alertCount > 0 && <span className="badge" aria-label={`${summary.alertCount} alerts`}>{summary.alertCount}</span>}
          </button>
        ))}
        <button className={`side-link ${tab === 'projection' ? 'on' : ''}`} onClick={() => goTo('projection')}
          aria-current={tab === 'projection' ? 'page' : undefined}>
          <Icon name="trend" />
          Projection
        </button>
      </nav>

      <main className="content">
        {banner}
        {tab === 'home' && (
          <DashboardScreen summary={summary} recent={recent}
            onAdd={(type) => setSheet({ kind: 'add', type })}
            onNewBudget={() => setSheet({ kind: 'budget' })}
            goTo={goTo} />
        )}
        {tab === 'activity' && (
          <TransactionsScreen engine={engine} version={version} categories={summary.categories}
            onAdd={() => setSheet({ kind: 'add', type: 'expense' })} onDelete={askDeleteTransaction} />
        )}
        {tab === 'budgets' && (
          <BudgetsScreen engine={engine} version={version}
            onNew={() => setSheet({ kind: 'budget' })}
            onEdit={(category, limit) => setSheet({ kind: 'budget', category, limit })}
            onRemove={askRemoveBudget} />
        )}
        {tab === 'projection' && <ProjectionScreen engine={engine} onBack={() => goTo('home')} />}
        {tab === 'settings' && <SettingsScreen summary={summary} onSaveBalance={saveStartingBalance} onReset={askReset} />}
      </main>

      <nav className="tabbar" aria-label="Main">
        {TABS.slice(0, 2).map((item) => (
          <button key={item.id} className={`tab ${tab === item.id ? 'on' : ''}`} onClick={() => goTo(item.id)} aria-current={tab === item.id ? 'page' : undefined}>
            <span className="tab-icon"><Icon name={item.icon} /></span>{item.label}
          </button>
        ))}
        <button className="tab-add" onClick={() => setSheet({ kind: 'add', type: 'expense' })} aria-label="Add transaction">
          <Icon name="plus" size={28} strokeWidth={2.4} />
        </button>
        {TABS.slice(2).map((item) => (
          <button key={item.id} className={`tab ${tab === item.id ? 'on' : ''}`} onClick={() => goTo(item.id)} aria-current={tab === item.id ? 'page' : undefined}>
            <span className="tab-icon">
              <Icon name={item.icon} />
              {item.id === 'budgets' && summary.alertCount > 0 && <span className="badge" aria-label={`${summary.alertCount} alerts`}>{summary.alertCount}</span>}
            </span>
            {item.label}
          </button>
        ))}
      </nav>

      {sheet?.kind === 'add' && (
        <AddTransactionSheet initialType={sheet.type} categories={summary.categories} onSave={saveTransaction} onClose={() => setSheet(null)} />
      )}
      {sheet?.kind === 'budget' && (
        <BudgetSheet editCategory={sheet.category} initialLimit={sheet.limit} categories={summary.categories}
          onSave={saveBudget} onClose={() => setSheet(null)} />
      )}

      {alert && (
        <Dialog title={alert.title} message={alert.message} tone="danger">
          <button className="btn btn-outline grow" onClick={() => { setAlert(null); goTo('budgets'); }}>View budgets</button>
          <button className="btn btn-primary grow" onClick={() => setAlert(null)} autoFocus>OK</button>
        </Dialog>
      )}

      {confirm && (
        <Dialog title={confirm.title} message={confirm.message} tone="danger">
          <button className="btn btn-outline grow" onClick={() => setConfirm(null)} autoFocus>Cancel</button>
          <button className="btn btn-danger grow" onClick={async () => { const c = confirm; setConfirm(null); await c.run(); }}>{confirm.action}</button>
        </Dialog>
      )}

      {toast && <div className="toast" role="status">{toast}</div>}
    </div>
  );
}
