import { useState, useEffect, useCallback } from 'react';
import axios from 'axios';
import Dropzone from './components/Dropzone';

import HistoryTable from './components/HistoryTable';
import Profile from './components/Profile';
import { CloudRain, LogOut, Sun, Moon } from 'lucide-react';
import { Toaster } from 'sonner';
import { motion, AnimatePresence } from 'framer-motion';
import Login from './components/Login';

interface CustomUser {
  email: string;
  displayName?: string;
  photoURL?: string;
}

export default function App() {
  const [history, setHistory] = useState([]);
  const [user, setUser] = useState<CustomUser | null>(null);
  const [loading, setLoading] = useState(true);
  const [activeTab, setActiveTab] = useState<'dashboard' | 'profile'>('dashboard');
  const [isDarkMode, setIsDarkMode] = useState(true);

  useEffect(() => {
    if (isDarkMode) {
      document.documentElement.classList.add('dark');
    } else {
      document.documentElement.classList.remove('dark');
    }
  }, [isDarkMode]);

  useEffect(() => {
    const stored = sessionStorage.getItem("corezip_user");
    if (stored) {
      try {
        setUser(JSON.parse(stored));
      } catch (e) {
        console.error("Failed to parse stored user", e);
      }
    }
    setLoading(false);
  }, []);

  const handleLoginSuccess = async (userData: CustomUser) => {
    setUser(userData);
    setActiveTab('dashboard');
    sessionStorage.setItem("corezip_user", JSON.stringify(userData));
    try {
      await axios.post(`http://${window.location.hostname}:8080/api/users`, {
        email: userData.email,
        displayName: userData.displayName,
        photoURL: userData.photoURL
      });
    } catch (err) {
      console.error("Failed to sync user data with backend", err);
    }
  };

  const handleLogout = () => {
    setUser(null);
    sessionStorage.removeItem("corezip_user");
  };

  const fetchHistory = useCallback(async () => {
    if (!user?.email) return;
    try {
      const res = await axios.get(`http://${window.location.hostname}:8080/api/history?email=${encodeURIComponent(user.email)}`);
      setHistory(res.data);
    } catch (err) {
      console.error(err);
    }
  }, [user]);

  useEffect(() => {
    if (user) {
      fetchHistory();
    }
  }, [user, fetchHistory]);

  if (loading) {
    return <div className="min-h-screen bg-slate-950 flex items-center justify-center text-white">Loading...</div>;
  }

  if (!user) {
    return (
      <>
        <Toaster theme={isDarkMode ? "dark" : "light"} position="top-right" />
        <Login onLoginSuccess={handleLoginSuccess} isDarkMode={isDarkMode} setIsDarkMode={setIsDarkMode} />
      </>
    );
  }

  return (
    <div className="min-h-screen bg-slate-50 dark:bg-gradient-to-br dark:from-slate-950 dark:via-slate-900 dark:to-slate-950 text-slate-800 dark:text-slate-100 font-sans selection:bg-blue-500/30 transition-colors duration-300">
      <Toaster theme="dark" position="top-right" />
      <motion.div 
        initial={{ opacity: 0, y: 20 }}
        animate={{ opacity: 1, y: 0 }}
        transition={{ duration: 0.5, ease: "easeOut" }}
        className="max-w-5xl mx-auto space-y-8 p-8"
      >
        
        {/* Header */}
        <header className="flex items-center space-x-4 pb-6 border-b border-white/5">
          <motion.div 
            whileHover={{ scale: 1.05, rotate: 5 }}
            className="p-1 bg-gradient-to-br from-blue-500/20 to-purple-500/20 border border-white/10 shadow-[0_0_15px_rgba(59,130,246,0.5)] rounded-2xl overflow-hidden"
          >
            <img src="/logo.png" alt="CoreZip Logo" className="w-12 h-12 object-cover rounded-xl" />
          </motion.div>
          <div>
            <h1 className="text-4xl font-extrabold tracking-tight bg-clip-text text-transparent bg-gradient-to-r from-blue-400 via-cyan-300 to-purple-400">
              CoreZip
            </h1>
            <p className="text-slate-400 font-medium mt-1">Logged in as <span className="text-blue-300">{user.email}</span></p>
          </div>
          
          <div className="flex-1"></div>

          {/* Removed Navigation Tabs */}

          <div className="flex items-center space-x-4">
            <button onClick={() => setIsDarkMode(!isDarkMode)} className="p-2 text-slate-400 hover:text-amber-400 transition-colors">
              {isDarkMode ? <Sun className="w-5 h-5" /> : <Moon className="w-5 h-5" />}
            </button>
            
            <div className="w-10 h-10 rounded-full bg-orange-600 border-2 border-emerald-400 flex items-center justify-center text-white font-bold text-lg cursor-pointer shadow-lg hover:scale-105 transition-transform" onClick={() => setActiveTab('profile')} title="View Profile">
              {user.displayName ? user.displayName.charAt(0).toUpperCase() : user.email.charAt(0).toUpperCase()}
            </div>
          </div>
        </header>

        <AnimatePresence mode="wait">
          {activeTab === 'dashboard' ? (
            <motion.div
              key="dashboard"
              initial={{ opacity: 0, y: 15 }}
              animate={{ opacity: 1, y: 0 }}
              exit={{ opacity: 0, y: -15 }}
              transition={{ duration: 0.3 }}
              className="space-y-8"
            >
              {/* Top Cards Removed */}

              <div className="grid grid-cols-1 xl:grid-cols-3 gap-8">
                {/* Left: Uploader */}
                <div className="xl:col-span-1 space-y-6">
                  <Dropzone onUploadSuccess={fetchHistory} userEmail={user.email!} />
                </div>

                {/* Right: History */}
                <div className="xl:col-span-2">
                  <HistoryTable history={history} onRefresh={fetchHistory} userEmail={user.email!} />
                </div>
              </div>
            </motion.div>
          ) : (
            <motion.div
              key="profile"
              initial={{ opacity: 0, y: 15 }}
              animate={{ opacity: 1, y: 0 }}
              exit={{ opacity: 0, y: -15 }}
              transition={{ duration: 0.3 }}
            >
              <Profile user={user} history={history} onLogout={handleLogout} onBack={() => setActiveTab('dashboard')} />
            </motion.div>
          )}
        </AnimatePresence>

      </motion.div>
      
      {/* Footer */}
      <footer className="text-center py-6 text-sm text-slate-500 dark:text-slate-400 border-t border-white/5 mt-8">
        Developed by <a href="https://www.linkedin.com/in/ayusrajj" target="_blank" rel="noopener noreferrer" className="text-blue-400 hover:text-blue-300 font-bold transition-colors">Ayush Raj</a>, IIT Guwahati
      </footer>
    </div>
  );
}
