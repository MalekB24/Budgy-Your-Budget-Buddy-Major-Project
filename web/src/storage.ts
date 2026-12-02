// storage.ts – keeps Budgy's save file in the browser's IndexedDB.
//
// The text stored here is exactly what C++ FileStorage writes ("BUDGY 1"
// format), so it is the same format as the console app's budgy_data.txt.
// IndexedDB is the browser's built-in database; it survives closing the app
// and works offline. Data never leaves this device.

const DB_NAME = 'budgy';
const STORE = 'files';
const SAVE_KEY = 'budgy_data.txt';

function openDatabase(): Promise<IDBDatabase> {
  return new Promise((resolve, reject) => {
    if (!('indexedDB' in window)) {
      reject(new Error('This browser does not support IndexedDB storage.'));
      return;
    }
    const request = indexedDB.open(DB_NAME, 1);
    request.onupgradeneeded = () => request.result.createObjectStore(STORE);
    request.onsuccess = () => resolve(request.result);
    request.onerror = () => reject(request.error ?? new Error('Could not open storage.'));
  });
}

async function run<T>(mode: IDBTransactionMode, action: (store: IDBObjectStore) => IDBRequest<T>): Promise<T> {
  const db = await openDatabase();
  try {
    return await new Promise<T>((resolve, reject) => {
      const tx = db.transaction(STORE, mode);
      const request = action(tx.objectStore(STORE));
      let result: T;
      request.onsuccess = () => { result = request.result; };
      // Resolve only when the transaction is fully written to disk.
      tx.oncomplete = () => resolve(result);
      tx.onerror = () => reject(tx.error ?? new Error('Storage error.'));
      tx.onabort = () => reject(tx.error ?? new Error('Storage was interrupted (the device may be full).'));
    });
  } finally {
    db.close();
  }
}

/** Returns the saved text, or null if Budgy has never saved on this device. */
export async function loadSaveFile(): Promise<string | null> {
  const value = await run<unknown>('readonly', (store) => store.get(SAVE_KEY));
  return typeof value === 'string' ? value : null;
}

export async function writeSaveFile(text: string): Promise<void> {
  await run('readwrite', (store) => store.put(text, SAVE_KEY));
}

/** Keeps a copy of data that failed to load, so it is never lost. */
export async function keepDamagedCopy(text: string): Promise<string> {
  const key = `damaged-${new Date().toISOString()}`;
  await run('readwrite', (store) => store.put(text, key));
  return key;
}

export async function deleteAllData(): Promise<void> {
  await run('readwrite', (store) => store.clear());
}

/** Asks the browser not to clear Budgy's storage when space runs low (no prompt). */
export async function requestPersistentStorage(): Promise<void> {
  try {
    if (navigator.storage?.persist) await navigator.storage.persist();
  } catch {
    // Not supported everywhere; Budgy still works without it.
  }
}
