import React from 'react';

const DigitRow = React.memo(({ index, style, data }) => {
    const { digits, highlightedIndex, digitsPerRow } = data;
    const rowStart = index * digitsPerRow;
    const rowDigits = digits.slice(rowStart, rowStart + digitsPerRow);

    if (rowDigits.length === 0) {
        return (
            <div
                style={style}
                className="bg-gradient-to-r from-slate-900 via-indigo-900 to-purple-900 px-4"
            >
                <div className="max-w-7xl mx-auto w-full flex items-center justify-center text-gray-400 font-mono text-sm">
                    Loading row {index + 1}...
                </div>
            </div>
        );
    }

    return (
        <div
            style={style}
            className="bg-gradient-to-r from-slate-900 via-indigo-900 to-purple-900 px-4"
        >
            <div className="max-w-7xl mx-auto w-full flex items-start font-mono text-base tracking-widest">
                {/* Row label */}
                <span className="w-16 flex-shrink-0 text-gray-500 text-sm pr-2 pt-1">
                    {rowStart + 1}
                </span>

                {/* Digits grid */}
                <div
                    className="grid gap-[1px] w-full"
                    style={{
                        gridTemplateColumns: `repeat(${digitsPerRow}, minmax(0, 1fr))`
                    }}
                >
                    {rowDigits.split('').map((digit, i) => {
                        const digitIndex = rowStart + i + 1;
                        const isHighlighted = digitIndex === highlightedIndex;

                        return (
                            <span
                                key={digitIndex}
                                className={`text-center py-[2px] transition-colors duration-200 ${isHighlighted
                                    ? 'bg-yellow-300 text-black font-semibold text-base rounded-md ring-2 ring-yellow-400 shadow-sm'
                                    : 'text-gray-200'
                                    }`}
                            >
                                {digit}
                            </span>
                        );
                    })}
                </div>
            </div>
        </div>
    );
});

export default DigitRow;
