<template>
  <div>
    <h1>欢迎使用 PhotoNest</h1>
    <p class="sub">基于 Edge WebView2 渲染的 Vue.js 界面，由本地 :8080 内置 HTTP 服务驱动。</p>

    <div v-if="error" class="card" style="border-color: var(--danger)">
      ⚠️ 无法连接后端服务（localhost:8080）。请先启动 C++ HTTP 服务。
    </div>

    <div class="grid" style="margin-top: 22px">
      <div class="card">
        <div class="title">图库总数</div>
        <div style="font-size: 32px; font-weight: 800; margin-top: 8px">{{ status.galleries ?? '—' }}</div>
      </div>
      <div class="card">
        <div class="title">图片总数</div>
        <div style="font-size: 32px; font-weight: 800; margin-top: 8px">{{ status.images ?? '—' }}</div>
      </div>
      <div class="card">
        <div class="title">存储占用</div>
        <div style="font-size: 32px; font-weight: 800; margin-top: 8px">{{ status.storage ?? '—' }}</div>
      </div>
    </div>

    <div style="margin-top: 26px; display: flex; gap: 12px">
      <router-link to="/gallery" class="btn btn-primary">浏览图库</router-link>
      <router-link to="/flags" class="btn">实验功能</router-link>
    </div>
  </div>
</template>

<script setup>
import { ref, onMounted } from 'vue'
import { api } from '@/api/client'

const status = ref({})
const error = ref(false)

onMounted(async () => {
  try {
    status.value = await api.getStatus()
  } catch (e) {
    error.value = true
  }
})
</script>

<style scoped>
.sub { color: var(--text-dim); margin-top: 6px; }
h1 { margin: 0; }
</style>
