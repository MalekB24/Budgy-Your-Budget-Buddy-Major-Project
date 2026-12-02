import { defineConfig } from 'vite';
import react from '@vitejs/plugin-react';
import { VitePWA } from 'vite-plugin-pwa';

// BUDGY_BASE is the folder the site is served from. GitHub Pages serves a
// project site at https://<user>.github.io/<repo>/, so the deploy workflow
// sets BUDGY_BASE=/<repo>/. Locally it is "/".
const base = process.env.BUDGY_BASE ?? '/';

export default defineConfig({
  base,
  plugins: [
    react(),
    VitePWA({
      registerType: 'autoUpdate',
      injectRegister: null, // registered in src/main.tsx
      includeAssets: ['favicon.svg', 'apple-touch-icon.png'],
      manifest: {
        name: 'Budgy – Your Budget Buddy',
        short_name: 'Budgy',
        description: 'A friendly budgeting app. Your data stays on this device.',
        theme_color: '#0E6B5C',
        background_color: '#F3F5F2',
        display: 'standalone',
        orientation: 'portrait',
        start_url: base,
        scope: base,
        icons: [
          { src: 'icons/icon-192.png', sizes: '192x192', type: 'image/png' },
          { src: 'icons/icon-512.png', sizes: '512x512', type: 'image/png' },
          { src: 'icons/icon-maskable-512.png', sizes: '512x512', type: 'image/png', purpose: 'maskable' },
        ],
      },
      workbox: {
        // Cache the app shell AND the WebAssembly engine so Budgy opens offline.
        globPatterns: ['**/*.{js,css,html,wasm,png,svg,webmanifest}'],
        navigateFallback: 'index.html',
        cleanupOutdatedCaches: true,
      },
    }),
  ],
});
