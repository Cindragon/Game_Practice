// End-to-end tests for the web build. Build it first:
//   emcmake cmake -S . -B build-web -DCMAKE_BUILD_TYPE=Release && cmake --build build-web
// then run:  npm test
import { defineConfig } from '@playwright/test';

export const shared = {
  testDir: 'tests/e2e',
  timeout: 60_000,
  // The games run in real time, so run one test at a time to keep their timing steady.
  workers: 1,
  retries: process.env.CI ? 1 : 0,
  reporter: process.env.CI ? [['list'], ['html', { open: 'never' }]] : 'list',
  use: {
    // Locally use the installed Edge (no browser download); CI installs Playwright's Chromium.
    channel: process.env.CI ? undefined : 'msedge',
    viewport: { width: 1000, height: 1000 },
    launchOptions: {
      args: ['--autoplay-policy=no-user-gesture-required', '--enable-unsafe-swiftshader'],
    },
    trace: 'retain-on-failure',
    screenshot: 'only-on-failure',
  },
};

export default defineConfig({
  ...shared,
  use: { ...shared.use, baseURL: 'http://127.0.0.1:8765/' },
  webServer: {
    command: 'node tests/e2e/serve.mjs build-web 8765',
    url: 'http://127.0.0.1:8765/',
    reuseExistingServer: !process.env.CI,
  },
});
