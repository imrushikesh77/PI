import { useState, useEffect, useCallback, useRef } from 'react';
import {
    DIGITS_PER_ROW_FOR_DESKTOP,
    DIGITS_PER_ROW_FOR_MOBILE,
    OVERSCAN_COUNT
} from '../constants';
import { fetchDigits } from '../services/api';

const usePiDigits = (initialTotal = 1000000) => {
    const [digits, setDigits] = useState('');
    const [totalDigits, setTotalDigits] = useState(initialTotal);
    const [digitsPerRow, setDigitsPerRow] = useState(() =>
        typeof window !== 'undefined' && window.innerWidth < 640
            ? DIGITS_PER_ROW_FOR_MOBILE
            : DIGITS_PER_ROW_FOR_DESKTOP
    );

    const isFetching = useRef(false);

    useEffect(() => {
        const updateDigitsPerRow = () => {
            const newVal =
                window.innerWidth < 640
                    ? DIGITS_PER_ROW_FOR_MOBILE
                    : DIGITS_PER_ROW_FOR_DESKTOP;

            setDigitsPerRow(newVal);
        };

        updateDigitsPerRow();
        window.addEventListener('resize', updateDigitsPerRow);
        return () => window.removeEventListener('resize', updateDigitsPerRow);
    }, []);

    // Fetch initial digits
    useEffect(() => {
        const loadInitialDigits = async () => {
            const initialLoadCount = digitsPerRow * (50 + OVERSCAN_COUNT);
            const initialDigits = await fetchDigits(0, initialLoadCount);
            setDigits(initialDigits);
        };
        loadInitialDigits();
    }, [digitsPerRow]);

    // Infinite scroll
    const handleItemsRendered = useCallback(
        async ({ visibleStopIndex }) => {
            if (isFetching.current) return;

            const requiredRows = visibleStopIndex + OVERSCAN_COUNT;
            const requiredDigits = requiredRows * digitsPerRow;

            if (digits.length < requiredDigits && digits.length < totalDigits) {
                isFetching.current = true;
                const toFetch = requiredDigits - digits.length;
                const newDigits = await fetchDigits(digits.length, toFetch);
                if (newDigits) {
                    setDigits((prev) => prev + newDigits);
                }
                isFetching.current = false;
            }
        },
        [digits.length, totalDigits, digitsPerRow]
    );

    return { digits, totalDigits, digitsPerRow, handleItemsRendered };
};

export { usePiDigits };
