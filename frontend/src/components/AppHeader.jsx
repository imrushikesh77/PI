import { Search } from 'react-feather';

const AppHeader = ({ inputValue, onInputChange, onSearch, onKeyPress, totalDigits }) => (
    <header className="flex-shrink-0 sticky top-0 z-20 border-b border-white/10 backdrop-blur-md bg-gradient-to-r from-slate-950/70 via-indigo-900/50 to-purple-900/50 p-4 shadow-md">
        <div className="max-w-7xl mx-auto flex items-center justify-between">

            {/* Left: 3. and title */}
            <div className="flex items-baseline">
                <h1 className="text-6xl sm:text-7xl font-bold text-cyan-400 select-none">3.</h1>
                <p className="ml-4 text-sm sm:text-base text-gray-400 hidden md:block">
                    An endless view of <span className="italic">π</span>
                </p>
            </div>

            {/* Right: Search input */}
            <div className="flex items-center gap-2 bg-white/10 hover:bg-white/15 transition-colors p-2 pl-3 rounded-lg shadow-inner">
                <input
                    type="text"
                    inputMode="numeric"
                    pattern="[0-9]*"
                    value={inputValue}
                    onChange={onInputChange}
                    onKeyPress={onKeyPress}
                    placeholder="Go to digit #"
                    className="bg-transparent w-28 md:w-40 placeholder-gray-400 text-gray-100 focus:outline-none"
                    min="1"
                    max={totalDigits}
                />
                <button
                    onClick={onSearch}
                    className="bg-cyan-500 hover:bg-cyan-400 text-black p-[6px] rounded-md transition"
                >
                    <Search size={20} />
                </button>
            </div>
        </div>
    </header>
);

export default AppHeader;
