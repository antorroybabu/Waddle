'use client'

import { QueryClient, QueryClientProvider } from '@tanstack/react-query'
import { useState, createContext, useContext, ReactNode } from 'react'
import { Toaster } from 'sonner'

// Auth Context
interface AuthUser {
  id: string
  email: string
  username: string
  displayName: string
  role: string
  avatarUrl?: string
}

interface AuthContextType {
  user: AuthUser | null
  token: string | null
  login: (user: AuthUser, token: string) => void
  logout: () => void
  isLoading: boolean
}

const AuthContext = createContext<AuthContextType | undefined>(undefined)

export const useAuth = () => {
  const context = useContext(AuthContext)
  if (!context) throw new Error('useAuth must be used within AuthProvider')
  return context
}

// Theme Context
type Theme = 'light' | 'dark'

interface ThemeContextType {
  theme: Theme
  setTheme: (theme: Theme) => void
  toggleTheme: () => void
}

const ThemeContext = createContext<ThemeContextType | undefined>(undefined)

export const useTheme = () => {
  const context = useContext(ThemeContext)
  if (!context) throw new Error('useTheme must be used within ThemeProvider')
  return context
}

export function Providers({ children }: { children: ReactNode }) {
  const [queryClient] = useState(() => new QueryClient({
    defaultOptions: {
      queries: {
        staleTime: 60 * 1000,
        refetchOnWindowFocus: false,
      },
    },
  }))

  const [theme, setTheme] = useState<Theme>('light')
  
  const toggleTheme = () => {
    setTheme(prev => prev === 'light' ? 'dark' : 'light')
  }

  // For demo purposes, no auth state
  const authValue: AuthContextType = {
    user: null,
    token: null,
    login: () => {},
    logout: () => {},
    isLoading: false,
  }

  const themeValue: ThemeContextType = {
    theme,
    setTheme,
    toggleTheme,
  }

  return (
    <QueryClientProvider client={queryClient}>
      <AuthContext.Provider value={authValue}>
        <ThemeContext.Provider value={themeValue}>
          {children}
          <Toaster position="top-right" />
        </ThemeContext.Provider>
      </AuthContext.Provider>
    </QueryClientProvider>
  )
}