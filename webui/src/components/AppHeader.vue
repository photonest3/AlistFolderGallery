<template>
  <header class="app-header">
    <div class="brand"><span class="dot"></span> PhotoNest</div>
    <nav class="nav">
      <router-link to="/">首页</router-link>
      <router-link to="/gallery">图库</router-link>
      <router-link to="/flags">实验功能</router-link>
    </nav>
    <div class="spacer"></div>
    <div class="theme-switch" role="group" aria-label="主题">
      <button :class="{ active: theme === 'light' }" @click="set('light')">浅色</button>
      <button :class="{ active: theme === 'system' }" @click="set('system')">跟随</button>
      <button :class="{ active: theme === 'dark' }" @click="set('dark')">深色</button>
    </div>
  </header>
</template>

<script setup>
import { ref } from 'vue'
import { applyTheme, currentTheme } from '@/theme'

const theme = ref(currentTheme())
function set(mode) {
  theme.value = mode
  applyTheme(mode)
}
</script>
