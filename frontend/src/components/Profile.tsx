import { motion } from 'framer-motion';
import { User as UserIcon, HardDrive, FileText, Percent, LogOut, ArrowLeft } from 'lucide-react';
import { toast } from 'sonner';

interface ProfileProps {
  user: {
    email: string;
    displayName?: string;
    photoURL?: string;
  };
  history: any[];
  onLogout: () => void;
  onBack: () => void;
}

export default function Profile({ user, history, onLogout, onBack }: ProfileProps) {
  // Compute analytics
  const totalFiles = history.length;
  
  let totalOriginal = 0;
  let totalCompressed = 0;
  history.forEach(item => {
    totalOriginal += item.original_size || 0;
    totalCompressed += item.compressed_size || 0;
  });
  
  const totalSaved = Math.max(0, totalOriginal - totalCompressed);
  const avgRatio = totalOriginal > 0 ? (totalCompressed / totalOriginal) * 100 : 0;

  const formatBytes = (bytes: number): string => {
    if (bytes === 0) return '0 B';
    const k = 1024;
    const sizes = ['B', 'KB', 'MB', 'GB'];
    const i = Math.floor(Math.log(bytes) / Math.log(k));
    return parseFloat((bytes / Math.pow(k, i)).toFixed(2)) + ' ' + sizes[i];
  };

  return (
    <div className="max-w-4xl mx-auto space-y-8">
      {/* Header Actions */}
      <div className="flex items-center justify-between glass p-4 rounded-2xl border border-slate-200 dark:border-white/5">
        <button 
          onClick={onBack}
          className="flex items-center space-x-2 px-4 py-2 bg-slate-100 dark:bg-slate-800 hover:bg-slate-200 dark:hover:bg-slate-700 text-slate-700 dark:text-slate-300 font-bold text-sm uppercase rounded-xl transition-colors border border-slate-300 dark:border-white/10"
        >
          <ArrowLeft className="w-4 h-4" />
          <span>Back to Dashboard</span>
        </button>
        <button 
          onClick={onLogout}
          className="flex items-center space-x-2 px-4 py-2 bg-red-50 dark:bg-red-500/10 hover:bg-red-100 dark:hover:bg-red-500/20 text-red-600 dark:text-red-400 font-bold text-sm uppercase rounded-xl transition-colors border border-red-200 dark:border-red-500/30"
        >
          <LogOut className="w-4 h-4" />
          <span>Logout</span>
        </button>
      </div>

      <div className="grid grid-cols-1 md:grid-cols-3 gap-8">
        {/* User Info Card */}
        <motion.div 
          initial={{ opacity: 0, y: 20 }}
          animate={{ opacity: 1, y: 0 }}
          className="glass p-8 rounded-3xl border border-slate-200 dark:border-white/5 shadow-xl text-center relative overflow-hidden md:col-span-1 flex flex-col items-center justify-center min-h-[350px]"
        >
          <div className="absolute top-0 right-0 w-32 h-32 bg-blue-500/10 dark:bg-blue-500/5 rounded-full blur-3xl -mr-16 -mt-16 pointer-events-none"></div>
          
          {user.photoURL ? (
            <img 
              src={user.photoURL} 
              alt={user.displayName || "User"} 
              className="w-32 h-32 rounded-full mx-auto border-4 border-white dark:border-slate-800 shadow-2xl mb-6 object-cover"
              referrerPolicy="no-referrer"
            />
          ) : (
            <div className="w-32 h-32 rounded-full bg-slate-100 dark:bg-slate-800 flex items-center justify-center mx-auto border-4 border-white dark:border-slate-700 mb-6 shadow-2xl">
              <UserIcon className="w-16 h-16 text-slate-400" />
            </div>
          )}
          
          <h3 className="text-2xl font-extrabold text-slate-900 dark:text-white mb-2">{user.displayName || "Anonymous User"}</h3>
          <p className="text-md text-slate-500 dark:text-slate-400 font-medium mb-6">{user.email}</p>
          
          <span className="inline-flex items-center px-4 py-2 rounded-full text-xs font-bold bg-blue-50 dark:bg-blue-500/10 text-blue-600 dark:text-blue-300 border border-blue-200 dark:border-blue-500/20 shadow-sm uppercase tracking-wider">
            Basic Free Account
          </span>
        </motion.div>

        {/* Stats Grid */}
        <div className="md:col-span-2 grid grid-cols-1 sm:grid-cols-2 gap-6">
          <motion.div 
            initial={{ opacity: 0, y: 20 }}
            animate={{ opacity: 1, y: 0 }}
            transition={{ delay: 0.1 }}
            className="glass p-6 rounded-3xl border border-slate-200 dark:border-white/5 shadow-xl flex flex-col justify-center min-h-[160px]"
          >
            <div className="flex items-center space-x-4 mb-4">
              <div className="p-3 bg-blue-100 dark:bg-blue-500/20 rounded-xl">
                <FileText className="w-6 h-6 text-blue-600 dark:text-blue-400" />
              </div>
              <h4 className="text-sm font-bold text-slate-500 dark:text-slate-400 uppercase tracking-wider">Processed Files</h4>
            </div>
            <span className="text-4xl font-extrabold text-slate-900 dark:text-white">{totalFiles}</span>
          </motion.div>

          <motion.div 
            initial={{ opacity: 0, y: 20 }}
            animate={{ opacity: 1, y: 0 }}
            transition={{ delay: 0.2 }}
            className="glass p-6 rounded-3xl border border-slate-200 dark:border-white/5 shadow-xl flex flex-col justify-center min-h-[160px]"
          >
            <div className="flex items-center space-x-4 mb-4">
              <div className="p-3 bg-emerald-100 dark:bg-emerald-500/20 rounded-xl">
                <HardDrive className="w-6 h-6 text-emerald-600 dark:text-emerald-400" />
              </div>
              <h4 className="text-sm font-bold text-slate-500 dark:text-slate-400 uppercase tracking-wider">Data Saved</h4>
            </div>
            <span className="text-4xl font-extrabold text-slate-900 dark:text-white">{formatBytes(totalSaved)}</span>
          </motion.div>

          <motion.div 
            initial={{ opacity: 0, y: 20 }}
            animate={{ opacity: 1, y: 0 }}
            transition={{ delay: 0.3 }}
            className="glass p-6 rounded-3xl border border-slate-200 dark:border-white/5 shadow-xl flex flex-col justify-center sm:col-span-2 min-h-[160px]"
          >
            <div className="flex items-center space-x-4 mb-4">
              <div className="p-3 bg-purple-100 dark:bg-purple-500/20 rounded-xl">
                <Percent className="w-6 h-6 text-purple-600 dark:text-purple-400" />
              </div>
              <h4 className="text-sm font-bold text-slate-500 dark:text-slate-400 uppercase tracking-wider">Average Compression Ratio</h4>
            </div>
            <div className="flex items-end justify-between">
              <span className="text-5xl font-extrabold text-slate-900 dark:text-white">{avgRatio.toFixed(1)}%</span>
              <p className="text-sm text-slate-500 dark:text-slate-400 max-w-[200px] text-right">
                Your compression tasks reduce files by an average of <span className="text-purple-600 dark:text-purple-400 font-bold">{(totalFiles > 0 ? 100 - avgRatio : 0).toFixed(1)}%</span> of their original size.
              </p>
            </div>
            {/* Progress bar */}
            <div className="w-full bg-slate-200 dark:bg-slate-800 h-3 rounded-full mt-6 overflow-hidden">
              <div 
                className="bg-gradient-to-r from-purple-500 to-blue-500 h-full rounded-full transition-all duration-1000 ease-out" 
                style={{ width: `${totalFiles > 0 ? Math.min(100, 100 - avgRatio) : 0}%` }}
              ></div>
            </div>
          </motion.div>
        </div>
      </div>
    </div>
  );
}
