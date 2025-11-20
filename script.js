// --- 1. Vehicle Class (Represents the object) ---
class Vehicle {
    constructor(plate, type, entryTime) {
        this.plate = plate;
        this.type = type;
        // Use a standard timestamp for the entry time
        this.entryTime = entryTime || new Date().getTime(); 
    }

    // Method for Polymorphism
    calculateFee(exitTime) {
        const entryDate = new Date(this.entryTime);
        const exitDate = new Date(exitTime);

        // Calculate time difference in hours
        const diffMs = exitDate - entryDate; // difference in milliseconds
        const hours = diffMs / (1000 * 60 * 60);

        let ratePerHour = 0;
        switch (this.type) {
            case 'Car':
                ratePerHour = 2.50;
                break;
            case 'Motorcycle':
                ratePerHour = 1.00;
                break;
            default:
                ratePerHour = 0;
        }

        // Apply a minimum fee if parked for less than 1 hour (for demonstration)
        const effectiveHours = Math.max(1, hours);

        let totalFee = effectiveHours * ratePerHour;
        
        // Round to 2 decimal places
        return Math.round(totalFee * 100) / 100;
    }
}

// --- 2. Parking Lot UI/Store Class (Manages the list and DOM) ---
class ParkingManager {
    // Encapsulation: Use local storage to persist data
    static getParkedVehicles() {
        const vehicles = localStorage.getItem('parkedVehicles');
        return vehicles ? JSON.parse(vehicles) : [];
    }

    static saveVehicle(vehicle) {
        const vehicles = ParkingManager.getParkedVehicles();
        vehicles.push(vehicle);
        localStorage.setItem('parkedVehicles', JSON.stringify(vehicles));
    }

    static removeVehicle(plate, exitTime) {
        let vehicles = ParkingManager.getParkedVehicles();
        let fee = 0;

        vehicles = vehicles.filter(v => {
            if (v.plate === plate) {
                // Recreate the Vehicle object to access the method
                const vehicleObj = new Vehicle(v.plate, v.type, v.entryTime); 
                fee = vehicleObj.calculateFee(exitTime);
                
                // Do NOT include this vehicle in the new list (it's being removed)
                return false; 
            }
            return true;
        });

        localStorage.setItem('parkedVehicles', JSON.stringify(vehicles));
        return fee;
    }

    // --- UI/DOM Methods (Abstraction) ---

    static displayVehicles() {
        const vehiclesData = ParkingManager.getParkedVehicles();
        const list = document.getElementById('parking-list');
        list.innerHTML = ''; // Clear existing list

        vehiclesData.forEach(v => ParkingManager.addVehicleToTable(v));
    }

    static addVehicleToTable(vehicle) {
        const list = document.getElementById('parking-list');
        const row = list.insertRow();
        
        // Format entry time for display
        const entryDate = new Date(vehicle.entryTime);
        const timeString = entryDate.toLocaleTimeString();

        row.innerHTML = `
            <td>${vehicle.plate}</td>
            <td>${vehicle.type}</td>
            <td>${timeString}</td>
            <td><button class="checkout-btn" data-plate="${vehicle.plate}">Check Out</button></td>
        `;
    }
    
    static showAlert(message, className = 'success') {
        alert(message); // Simple alert for web UI demo
        // For a more advanced UI, you would create a styled div element
    }
}

// --- 3. Event Listeners (Tying everything together) ---

// Load vehicles when the page loads
document.addEventListener('DOMContentLoaded', ParkingManager.displayVehicles);

// Handle Park/Check In Form Submission
document.getElementById('parking-form').addEventListener('submit', (e) => {
    e.preventDefault(); // Stop form from refreshing the page

    const plateInput = document.getElementById('plate');
    const typeInput = document.getElementById('type');
    
    const plate = plateInput.value.toUpperCase();
    const type = typeInput.value;

    if (plate === '') {
        ParkingManager.showAlert('Please enter a license plate.', 'error');
        return;
    }
    
    const newVehicle = new Vehicle(plate, type);

    // Save vehicle to "database" (Local Storage)
    ParkingManager.saveVehicle(newVehicle);
    
    // Update the UI
    ParkingManager.addVehicleToTable(newVehicle);

    // Clear form
    plateInput.value = '';
    
    ParkingManager.showAlert(`Vehicle ${plate} parked successfully!`, 'success');
});

// Handle Checkout/Remove Button Click
document.getElementById('parking-list').addEventListener('click', (e) => {
    if (e.target.classList.contains('checkout-btn')) {
        const plate = e.target.getAttribute('data-plate');
        const exitTime = new Date().getTime(); // Capture exit time
        
        const fee = ParkingManager.removeVehicle(plate, exitTime);
        
        // Remove row from table
        e.target.closest('tr').remove();
        
        ParkingManager.showAlert(`Vehicle ${plate} checked out. Fee due: $${fee}`, 'info');
    }
});