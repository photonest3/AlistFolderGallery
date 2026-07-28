import { createApp } from 'vue'
import App from './App.vue'
import router from './router'
import { applyTheme } from './theme'
import './styles/main.css'

// Apply persisted theme before mount to avoid a flash of the wrong theme.
applyTheme(localStorage.getItem('photonest-theme') || 'system')

createApp(App).use(router).mount('#app')
