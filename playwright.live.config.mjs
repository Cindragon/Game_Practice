// Same tests, run against the published site:  npm run test:live
import { defineConfig } from '@playwright/test';
import { shared } from './playwright.config.mjs';

export default defineConfig({
  ...shared,
  use: { ...shared.use, baseURL: 'https://cindragon.github.io/Game_Practice/' },
});
