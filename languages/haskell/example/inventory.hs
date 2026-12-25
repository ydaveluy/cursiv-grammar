{-# LANGUAGE ScopedTypeVariables #-}

-- | A small stock keeping program: items, movements and reports.
module Warehouse.Inventory (Item (..), Movement (..), Stock, applyMovement, report, main) where

import qualified Data.Map as Map
import Data.List (foldl', sortOn, intercalate)
import Data.Maybe (fromMaybe, mapMaybe)
import Control.Monad (forM_, when, unless)
import Text.Printf (printf)

{- Quantities are whole units.
   Prices are kept in cents, so that no rounding happens while adding. -}

newtype Sku = Sku String deriving (Eq, Ord, Show)

data Category = Tool | Fastener | Paint | Safety deriving (Eq, Ord, Show, Enum, Bounded)

data Item = Item {
    itemSku :: Sku,
    itemName :: String,
    itemCategory :: Category,
    unitCents :: Int,
    reorderLevel :: Int
  } deriving (Eq, Show)

data Movement = Received Sku Int | Shipped Sku Int | Counted Sku Int | Discontinued Sku deriving (Show)

data Problem = UnknownSku Sku | NotEnough Sku Int Int | NegativeQuantity Int

instance Show Problem where
    show (UnknownSku (Sku s)) = "unknown item " ++ s
    show (NotEnough (Sku s) wanted have) = "not enough " ++ s ++ ": wanted " ++ show wanted ++ ", have " ++ show have
    show (NegativeQuantity n) = "negative quantity " ++ show n

type Catalog = Map.Map Sku Item

type Stock = Map.Map Sku Int

class Describe a where
    describe :: a -> String
    describeAll :: [a] -> String
    describeAll xs = unlines (map describe xs)

instance Describe Item where
    describe item = printf "%-10s %-24s %s" code (itemName item) (show (itemCategory item)) where
        Sku code = itemSku item

instance Describe Movement where
    describe movement = case movement of
        Received (Sku s) n -> "in  " ++ s ++ " +" ++ show n
        Shipped (Sku s) n -> "out " ++ s ++ " -" ++ show n
        Counted (Sku s) n -> "set " ++ s ++ " =" ++ show n
        Discontinued (Sku s) -> "end " ++ s

mkItem :: String -> String -> Category -> Int -> Int -> Item
mkItem code name category cents level = Item { itemSku = Sku code, itemName = name, itemCategory = category, unitCents = cents, reorderLevel = level }

catalog :: Catalog
catalog = Map.fromList [ (itemSku item, item) | item <- items ] where
    items = [
        mkItem "HAM-01" "claw hammer" Tool 1299 5,
        mkItem "SAW-02" "panel saw" Tool 1850 3,
        mkItem "SCR-40" "wood screws 40mm" Fastener 420 50,
        mkItem "NAIL-25" "nails 25mm" Fastener 310 40,
        mkItem "PNT-WH" "white paint 2.5l" Paint 2190 8,
        mkItem "PNT-BL" "blue paint 1l" Paint 1175 4,
        mkItem "GLV-M" "work gloves" Safety 650 12,
        mkItem "GOG-01" "goggles" Safety 899 6
      ]

lookupItem :: Catalog -> Sku -> Either Problem Item
lookupItem items sku = maybe (Left (UnknownSku sku)) Right (Map.lookup sku items)

onHand :: Sku -> Stock -> Int
onHand sku = fromMaybe 0 . Map.lookup sku

checkPositive :: Int -> Either Problem Int
checkPositive n = if n < 0 then Left (NegativeQuantity n) else Right n

applyMovement :: Catalog -> Stock -> Movement -> Either Problem Stock
applyMovement items stock (Received sku n) = do
    _ <- lookupItem items sku
    amount <- checkPositive n
    pure (Map.insertWith (+) sku amount stock)
applyMovement items stock (Shipped sku n) = do
    _ <- lookupItem items sku
    amount <- checkPositive n
    let have = onHand sku stock
    if amount > have then Left (NotEnough sku amount have) else pure (Map.insert sku (have - amount) stock)
applyMovement items stock (Counted sku n) = do
    _ <- lookupItem items sku
    amount <- checkPositive n
    pure (Map.insert sku amount stock)
applyMovement _ stock (Discontinued sku) = pure (Map.delete sku stock)

-- Failed movements are kept aside, the others change the stock.
replay :: Catalog -> [Movement] -> (Stock, [(Int, Problem)])
replay items = foldl' step (Map.empty, []) . zip [1 ..] where
    step (stock, failures) (line, movement) = case applyMovement items stock movement of
        Left problem -> (stock, failures ++ [(line, problem)])
        Right next -> (next, failures)

value :: Catalog -> Stock -> Int
value items stock = sum (mapMaybe worth (Map.toList stock)) where
    worth (sku, n) = fmap (\item -> n * unitCents item) (Map.lookup sku items)

money :: Int -> String
money cents = let (units, rest) = cents `divMod` 100 in show units ++ "." ++ pad (show rest) where
    pad digits = replicate (2 - length digits) '0' ++ digits

toReorder :: Catalog -> Stock -> [(Item, Int)]
toReorder items stock = sortOn (negate . snd) [ (item, missing) | item <- Map.elems items, let missing = reorderLevel item - onHand (itemSku item) stock, missing > 0 ]

byCategory :: Catalog -> Stock -> Map.Map Category Int
byCategory items stock = Map.fromListWith (+) [ (itemCategory item, n * unitCents item) | (sku, n) <- Map.toList stock, Just item <- [Map.lookup sku items] ]

bar :: Int -> Int -> String
bar total part = if total <= 0 then "" else replicate width '#' ++ replicate (20 - width) '.' where
    width = (part * 20) `div` total

-- A short label for the level of one item.
level :: Int -> Int -> String
level have wanted = case compare have wanted of
    LT -> if have == 0 then "empty" else "low"
    EQ -> "at limit"
    GT -> "fine"

report :: Catalog -> Stock -> String
report items stock = intercalate "\n" (header : rows ++ [footer]) where
    header = "item\tcount\tvalue"
    rows = map row (Map.toList stock)
    row (Sku code, n) = code ++ "\t" ++ level n (maybe 0 reorderLevel (Map.lookup (Sku code) items)) ++ "\t" ++ show n ++ "\t" ++ money (n * price (Sku code))
    price sku = maybe 0 unitCents (Map.lookup sku items)
    footer = "total\t\t" ++ money (value items stock)

movements :: [Movement]
movements = [
    Received (Sku "HAM-01") 12,
    Received (Sku "SCR-40") 200,
    Received (Sku "PNT-WH") 10,
    Received (Sku "GLV-M") 30,
    Shipped (Sku "HAM-01") 4,
    Shipped (Sku "SCR-40") 175,
    Shipped (Sku "PNT-BL") 1,
    Counted (Sku "GLV-M") 28,
    Received (Sku "XXX-00") 3,
    Received (Sku "NAIL-25") (-5),
    Discontinued (Sku "PNT-WH")
  ]

main :: IO ()
main = do
    let (stock, failures) = replay catalog movements
    putStrLn "Movements:"
    forM_ movements $ \movement -> putStrLn ("  " ++ describe movement)
    unless (null failures) $ do
        putStrLn "Rejected:"
        forM_ failures $ \(line, problem) -> printf "  line %d: %s\n" (line :: Int) (show problem)
    putStrLn (report catalog stock)
    let totals = byCategory catalog stock
    let overall = sum (Map.elems totals)
    forM_ [minBound .. maxBound] $ \(category :: Category) -> do
        let part = Map.findWithDefault 0 category totals
        printf "%-10s [%s] %s\n" (show category) (bar overall part) (money part)
    let orders = toReorder catalog stock
    when (not (null orders)) $ putStrLn "Reorder:"
    forM_ orders $ \(item, missing) -> putStrLn ("  " ++ describe item ++ " x" ++ show (2 * missing))
    print (value catalog stock > 0x1F4, 1.5e3, 'x', "end\t\"of\" report")
