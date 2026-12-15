// engine.ts – the only file that talks to the C++ engine.
//
// The C++ classes (BudgetManager, AlertSystem, FileStorage, Validation,
// SixMonthProjection) are compiled to WebAssembly by scripts/build-wasm.sh.
// This file loads that module and turns its JSON answers into typed TypeScript objects.
// No money math happens here or anywhere else in the web app.
import createBudgyModule, { type BudgyWebEngine } from './wasm/budgy_core.js';

export interface Money {
  cents: number;
  text: string; // e.g. "$1,234.56", formatted by Validation::formatCents
}

export type BudgetStatus = 'ontrack' | 'near' | 'reached' | 'exceeded';

export interface BudgetView {
  category: string;
  limit: Money;
  limitInput: string;
  spent: Money;
  remaining: Money;
  over: Money;
  percent: number;
  status: BudgetStatus;
  statusLabel: string;
  isAlert: boolean;
  alertMessage: string;
}

export interface Summary {
  month: string;
  balance: Money;
  startingBalance: Money;
  startingBalanceInput: string;
  transactionCount: number;
  income: Money;
  expenses: Money;
  net: Money;
  budgetLimitTotal: Money;
  budgetSpentTotal: Money;
  budgetRemainingTotal: Money;
  alertCount: number;
  budgets: BudgetView[];
  categories: string[];
}

export interface TransactionView {
  index: number;
  type: 'income' | 'expense';
  amount: Money;
  description: string;
  category: string;
  date: string;
}

export interface TransactionList {
  items: TransactionView[];
  income: Money;
  expenses: Money;
}

export interface BudgetAlert {
  title: string;
  message: string;
  status: BudgetStatus;
}

export interface AddResult {
  error: string;
  field: '' | 'amount' | 'description' | 'category' | 'date';
  alert: BudgetAlert | null;
}

/** Six month-end balances from C++ SixMonthProjection. Always estimates. */
export interface Projection {
  error: string;
  field: '' | 'income' | 'expenses';
  isEstimate: true;
  currentBalance: Money;
  monthlyIncome: Money;
  monthlyExpenses: Money;
  monthlyChange: Money;
  balances: Money[];
}

export type TypeFilter = 'all' | 'income' | 'expense';

export class Engine {
  private constructor(private readonly core: BudgyWebEngine) {}

  static async load(): Promise<Engine> {
    const module = await createBudgyModule();
    return new Engine(new module.BudgyWebEngine());
  }

  // Saving and loading (through C++ FileStorage)
  loadSavedText(text: string): string { return this.core.loadSavedText(text); }
  savedText(): string { return this.core.savedText(); }
  checkSavedText(text: string): string { return this.core.checkSavedText(text); }
  lastStorageError(): string { return this.core.lastStorageError(); }

  // Actions
  startFresh(balance: string): string { return this.core.startFresh(balance); }
  setStartingBalance(balance: string): string { return this.core.setStartingBalance(balance); }
  addTransaction(isIncome: boolean, amount: string, description: string, category: string, date: string): AddResult {
    return JSON.parse(this.core.addTransaction(isIncome, amount, description, category, date)) as AddResult;
  }
  removeTransaction(index: number): boolean { return this.core.removeTransaction(index); }
  setBudget(category: string, limit: string): string { return this.core.setBudget(category, limit); }
  removeBudget(category: string): boolean { return this.core.removeBudget(category); }
  reset(): void { this.core.reset(); }
  sixMonthProjection(income: string, expenses: string): Projection {
    return JSON.parse(this.core.getSixMonthProjection(income, expenses)) as Projection;
  }

  // Views
  summary(month: string): Summary { return JSON.parse(this.core.summaryJson(month)) as Summary; }
  transactions(month: string, category: string, type: TypeFilter): TransactionList {
    return JSON.parse(this.core.transactionsJson(month, category, type)) as TransactionList;
  }
  months(): string[] { return JSON.parse(this.core.monthsJson()) as string[]; }
  isValidDate(date: string): boolean { return this.core.isValidDate(date); }
}
