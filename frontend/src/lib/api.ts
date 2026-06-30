import axios from 'axios'

const API_URL = process.env.NEXT_PUBLIC_API_URL || 'http://localhost:8080/api'

export const api = axios.create({
  baseURL: API_URL,
  headers: { 'Content-Type': 'application/json' },
})

api.interceptors.request.use((config) => {
  const token = localStorage.getItem('token')
  if (token) config.headers.Authorization = `Bearer ${token}`
  return config
})

export const authApi = {
  login: (email: string, password: string) => api.post('/auth/login', { email, password }),
  register: (data: { email: string; password: string; username: string; displayName: string }) => api.post('/auth/register', data),
  logout: () => api.post('/auth/logout'),
  getMe: () => api.get('/auth/me'),
}

export const usersApi = {
  getUser: (id: string) => api.get(`/users/${id}`),
  updateProfile: (id: string, data: any) => api.put(`/users/${id}`, data),
  follow: (id: string) => api.post(`/users/${id}/follow`),
  unfollow: (id: string) => api.delete(`/users/${id}/follow`),
  search: (q: string) => api.get('/users/search', { params: { q } }),
}

export const postsApi = {
  create: (data: { content: string; imageUrl?: string }) => api.post('/posts', data),
  getPost: (id: string) => api.get(`/posts/${id}`),
  delete: (id: string) => api.delete(`/posts/${id}`),
  like: (id: string) => api.post(`/posts/${id}/like`),
  addComment: (id: string, content: string) => api.post(`/posts/${id}/comments`, { content }),
  getComments: (id: string) => api.get(`/posts/${id}/comments`),
}

export const feedApi = {
  getFollowing: (page = 1) => api.get('/feed/following', { params: { page } }),
  getDiscovery: (page = 1) => api.get('/feed/discovery', { params: { page } }),
  getTrending: () => api.get('/feed/trending'),
}

export const messagesApi = {
  getConversations: () => api.get('/messages/conversations'),
  getMessages: (userId: string) => api.get(`/messages/${userId}`),
  send: (userId: string, content: string) => api.post(`/messages/${userId}`, { content }),
  markRead: (conversationId: string) => api.post(`/messages/read/${conversationId}`),
}

export const communitiesApi = {
  list: (q?: string) => api.get('/communities', { params: q ? { q } : {} }),
  get: (id: string) => api.get(`/communities/${id}`),
  create: (data: { name: string; description: string; rules?: string }) => api.post('/communities', data),
  join: (id: string) => api.post(`/communities/${id}/join`),
  leave: (id: string) => api.post(`/communities/${id}/leave`),
}

export const businessApi = {
  createProfile: (data: any) => api.post('/business/profile', data),
  getProfile: (id: string) => api.get(`/business/profile/${id}`),
  createAd: (data: any) => api.post('/business/advertisements', data),
  listAds: () => api.get('/business/advertisements'),
  getAnalytics: () => api.get('/business/analytics'),
}

export const adminApi = {
  getStats: () => api.get('/admin/stats'),
  getReports: (page = 1) => api.get('/admin/reports', { params: { page } }),
  resolveReport: (id: string) => api.post(`/admin/reports/${id}/resolve`),
  suspendUser: (id: string, reason: string) => api.post(`/admin/users/${id}/suspend`, { reason }),
  banUser: (id: string, reason: string) => api.post(`/admin/users/${id}/ban`, { reason }),
  verifyUser: (id: string) => api.post(`/admin/users/${id}/verify`),
  getAuditLogs: (page = 1) => api.get('/admin/audit-logs', { params: { page } }),
}
