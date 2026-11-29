let areKeepersShown=false;

function logoutUser() {
    var xhr = new XMLHttpRequest();
    xhr.onload = function () {
        if (xhr.readyState === 4 && xhr.status === 200) {
            window.location.href = 'index.html';
        } else if (xhr.status !== 200) {
            console.error("Logout failed");
        }
    };
    xhr.open('POST', '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/logoutUser');
    xhr.send();
}

let weakPass=false;  //Initialize with true so a blank password at first won't work.
let lat;
let lon;

document.getElementById('updateButton').addEventListener('click', function(event) {
    if(weakPass){
        event.preventDefault();
        return;
    }
    event.preventDefault();
    console.log("Updating!");
    updatePOST();
});

function getValues(){
    return new Promise((resolve, reject) => {
        var xhr = new XMLHttpRequest();
        xhr.open('GET', '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/returnLoggedValues', true);
        xhr.setRequestHeader('Content-Type', 'application/json');
        xhr.onreadystatechange = function () {
            if (xhr.readyState === 4 && xhr.status === 200) {
                var response = JSON.parse(xhr.responseText);
                for (var key in response) {
                    if (response.hasOwnProperty(key)) {
                        if (key === "gender") {
                            var genderRadios = document.getElementsByName("gender");
                            for (var i = 0; i < genderRadios.length; i++) {
                                if (genderRadios[i].value === response[key]) {
                                    genderRadios[i].checked = true;
                                }
                            }
                        } else if (key === "password") {
                            document.getElementById('password').value = response[key];
                        } else if (key === "country") {
                            var countrySelect = document.getElementById("country");
                            countrySelect.value = response[key];
                        } else if (key === "lat") {
                            lat = response[key];
                        } else if (key === "lon") {
                            lon = response[key];
                        } else {
                            var elem = document.getElementById(key);
                            if (elem) {
                                elem.value = response[key];
                            }
                        }
                    }
                }
                resolve();
            }
            else{
                // reject("Error with status code: " + xhr.status);
            }
        }
        xhr.send();
    });
}

document.getElementById("country").addEventListener("change", resetMap);
document.getElementById("city").addEventListener("change", resetMap);
document.getElementById("address").addEventListener("change", resetMap);

document.getElementById("showMap").addEventListener("click", createMap);
document.getElementById("verifyLocation").addEventListener("click", verifyLocation);

/**!!Functions!!**/

function checkPasswordStrength() {
    const password = document.getElementById('password').value;
    const message = document.getElementById('passStrengthMsg');
    const prohibitedWords = ['cat', 'dog', 'gata', 'skulos'];
    let strongRegex = new RegExp('(?=.*[a-z])(?=.*[A-Z])(?=.*[0-9])(?=.*[!@#\$%\^&\*])');

    for (let word of prohibitedWords) {
        if (password.includes(word)) {
            message.innerText = 'Password contains a prohibited sequence.';
            message.style.color='crimson';
            message.style.visibility='visible';
            weakPass=true;
            return;
        }
    }

    let totalDigits=0;
    for(let i=0; i<password.length; i++){
        for(let j=0; j<10; j++){
            if(password.charAt(i)===j.toString()){
                totalDigits++;
                break;
            }
        }
    }
    if(totalDigits>=password.length/2){
        message.innerText = 'Weak Password.';
        message.style.color='crimson';
        message.style.visibility='visible';
        weakPass=true;
        return;
    }


    if(strongRegex.test(password)){
        message.innerText = 'Strong Password.';
        message.style.visibility='visible';
        message.style.color='green';
        weakPass=false;
        return;
    }

    message.innerText = 'Medium password.';
    message.style.visibility='visible';
    message.style.color='gray';
    weakPass=false;
}

function handleAccommodationChange() {
    const petAccommodation = document.getElementById("petAccommodation");
    const catKeeper = document.getElementById("catKeeper");
    const catPrice = document.getElementById("catPriceWindow");

    if (petAccommodation.value === "Outdoor") {
        catKeeper.checked = false;
        document.getElementById('catPrice').value='0';
        catKeeper.disabled = true;
        catPrice.style.display = "none";
    } else {
        catKeeper.disabled = false;
        document.getElementById('catPrice').value='8';
        catPrice.style.display = "block";
    }
}

async function verifyLocation() {
    const encodedAddress = encodeURIComponent(document.getElementById("address").value);
    const encodedCity = encodeURIComponent(document.getElementById("city").value);
    const encodedCountry = encodeURIComponent(document.getElementById("country").value);
    const message = document.getElementById("locationMessage");

    const options = {
        method: 'GET',
        url: 'https://forward-reverse-geocoding.p.rapidapi.com/v1/forward',
        params: {
            format: 'json',
            //street: encodedAddress,
            street: document.getElementById("address").value,
            city: encodedCity,
            country: encodedCountry,
            'accept-language': 'en',
            polygon_threshold: '0.0'
        },
        headers: {
            'X-RapidAPI-Key': 'e74ef35b8bmshae0f4a60bb0f667p13c513jsn2576b6b18254',
            'X-RapidAPI-Host': 'forward-reverse-geocoding.p.rapidapi.com'
        }
    };

    try {
        const response = await axios.request(options);
        const result = response.data;

        if (result && result.length > 0) {
            const location = result[0];
            if (location.display_name.includes("Heraklion") && location.display_name.includes("Crete")) {
                message.textContent = "Location verified in Heraklion, Crete.";
                lon = location.lon;
                lat = location.lat;
                document.getElementById("showMap").disabled = false;
            } else {
                message.textContent = "Service is only available in Heraklion, Crete.";
                document.getElementById("showMap").disabled = true;
            }
        } else {
            message.textContent = "Location not found. Please check your address.";
            document.getElementById("showMap").disabled = true;
        }
    } catch (error) {
        document.getElementById("showMap").disabled = true;
        message.textContent = "An error occurred while verifying the location.";
    }
}

function createMap() {
    //Remove previous map instances if any
    document.getElementById('map').innerHTML = "";

    const transformedCoords = ol.proj.transform([lon, lat], 'EPSG:4326', 'EPSG:3857');

    //Create the map
    const map = new ol.Map({
        target: 'map',
        layers: [
            new ol.layer.Tile({
                source: new ol.source.OSM()
            })
        ],
        view: new ol.View({
            center: transformedCoords,
            zoom: 10
        })
    });

    const marker = new ol.Feature({
        geometry: new ol.geom.Point(transformedCoords)
    });

    //Make Vector source
    const vectorSource = new ol.source.Vector({
        features: [marker]
    });

    //Make Vector layer
    const markerVectorLayer = new ol.layer.Vector({
        source: vectorSource,
    });

    //Add Vector layer to map
    map.addLayer(markerVectorLayer);
    document.getElementById("map").style.height = '200px';
    document.getElementById("map").style.width = '200px';
}

function resetMap() {
    document.getElementById('map').innerHTML = "";
    document.getElementById('map').style.height = '0';
    document.getElementById('map').style.width = '0';
    document.getElementById('showMap').disabled = true;
}

function getSelectedGenderValue() {
    let radios = document.getElementsByName('gender');
    for (let i = 0; i < radios.length; i++) {
        if (radios[i].checked) {
            return radios[i].value;
        }
    }
    return null;
}

function updatePOST(){
    var xhr = new XMLHttpRequest();
    xhr.open("POST", '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/returnLoggedValues', true);
    xhr.setRequestHeader("Content-Type", "application/json");
    var jsonData = JSON.stringify({
        "username": document.getElementById('username').value,
        "password": document.getElementById('password').value,
        "firstname": document.getElementById('firstname').value,
        "lastname": document.getElementById('lastname').value,
        "birthdate": document.getElementById('birthdate').value,
        "gender": getSelectedGenderValue(),
        "job": document.getElementById('job').value,
        "country": document.getElementById('country').value,
        "city": document.getElementById('city').value,
        "address": document.getElementById('address').value,
        "lat": lat,
        "lon": lon,
        "telephone": document.getElementById('telephone').value,
        "personalpage": document.getElementById('personalpage').value,
    });
    xhr.onreadystatechange = function () {
        if (xhr.readyState === 4 && xhr.status === 200) {
            console.log("Update done!");
        }
    };
    xhr.send(jsonData);
}

function toggleForm() {
    var form = document.getElementById('updateForm');
    if (form.style.display === 'none' || form.style.display === '') {
        form.style.display = 'block';
        document.getElementById('showButton').innerHTML='Hide update form'
    } else {
        form.style.display = 'none';
        document.getElementById('showButton').innerHTML='I want to change my info!'
    }
}

document.getElementById('addPetButton').addEventListener('click', function(event) {
    var xhr = new XMLHttpRequest();
    xhr.open("POST", '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/addPetToPetOwner', true);
    xhr.setRequestHeader("Content-Type", "application/json");
    var jsonData = JSON.stringify({
        "type": document.getElementById('type').value,
        "breed": document.getElementById('breed').value,
        "gender": document.getElementById('gender').value,
        "name": document.getElementById('name').value,
        "birthyear": document.getElementById('birthyear').value,
        "weight": document.getElementById('weight').value,
        "description": document.getElementById('description').value,
        "photo": document.getElementById('photo').value
    });
    xhr.onreadystatechange = function () {
        if (xhr.readyState === 4 && xhr.status === 200) {
            alert("Pet Added!");
            document.getElementById('updateForm').style.display="none";
        }
        else if(xhr.readyState===4 && xhr.status!==200){
            alert("Failed to add pet!");
        }
    };
    xhr.send(jsonData);
});

function getPet(){
    return new Promise((resolve, reject) => {
        var xhr = new XMLHttpRequest();
        xhr.open("GET", '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/addPetToPetOwner', true);
        xhr.onreadystatechange = function () {
            if (xhr.readyState === 4 && xhr.status === 200) {
                var pet = JSON.parse(xhr.responseText);
                if (pet) {
                    document.getElementById('petType').value=pet.type;
                    document.getElementById('petType').textContent = pet.type;
                    document.getElementById('petBreed').textContent = pet.breed;
                    document.getElementById('petGender').textContent = pet.gender;
                    document.getElementById('petName').textContent = pet.name;
                    document.getElementById('petBirthyear').textContent = pet.birthyear;
                    document.getElementById('petWeight').textContent = pet.weight;
                    document.getElementById('petDescription').textContent = pet.description;
                    document.getElementById('petPhoto').src = pet.photo;
                    document.getElementById('petInfo').style.display = 'block';
                    document.getElementById('addPetForm').style.display = 'none';
                    resolve();
                } else {
                    document.getElementById('addPetForm').style.display = 'block';
                }
            }
        };
        xhr.send();
    });
}
function submitReview() {
    var reviewText = document.getElementById('reviewText').value;
    var reviewScore = document.getElementById('reviewScore').value;
    var ownerId = document.getElementById('ownerId').value;
    var keeperId = document.getElementById('keeperId').value;
    var xhr = new XMLHttpRequest();
    xhr.open("POST", '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/SubmitReview?owner_id='+encodeURIComponent(ownerId)
        + "&keeper_id=" + encodeURIComponent(keeperId) + "&reviewText=" + encodeURIComponent(reviewText)
        + "&reviewScore=" + encodeURIComponent(reviewScore), true);
    xhr.onreadystatechange = function () {
        if (xhr.readyState === 4 && xhr.status === 200) {
            alert("Review submitted successfully!");
            document.getElementById('reviewSection').style.display="none";
        } else if (xhr.readyState === 4) {
            alert("Failed to submit review: " + xhr.responseText);
        }
    };
    xhr.send();
}
document.getElementById('submitReviewButton').addEventListener('click', function(event) {
    event.preventDefault();
    submitReview();
});

function fetchBookingDetails() {
    return new Promise((resolve, reject) => {
        var bookingId = document.getElementById('reviewbookingId').value;
        var xhr = new XMLHttpRequest();
        xhr.onreadystatechange = function () {
            if (xhr.readyState === 4) {
                if (xhr.status === 200) {
                    var response = JSON.parse(xhr.responseText);
                    document.getElementById('keeperId').value=response.keeperId;
                    document.getElementById('ownerId').value=response.ownerId;
                    document.getElementById('keeperName').innerHTML=response.keeperFirstName + " " + response.keeperLastName;
                    resolve();
                } else {
                    console.error("Error fetching booking details");
                }
            }
        };
        xhr.open("GET", "/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/BookingDetails?bookingId=" + bookingId, true);
        xhr.send();
    });
}
function getFinishedBookingId() {
    return new Promise((resolve, reject) => {
        var username = document.getElementById('username').value;
        var url = '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/BookingIdParse?username=' + encodeURIComponent(username)
        + '&status=' + encodeURIComponent("finished");

        var xhr = new XMLHttpRequest();
        xhr.open("GET", url, true);
        xhr.onreadystatechange = function() {
            if (xhr.readyState === 4 && (xhr.status === 200 || xhr.status===201 || xhr.status===202)) {
                var booking = JSON.parse(xhr.responseText);
                document.getElementById('reviewbookingId').value = booking.booking_id;
                resolve();
            }
            else if(xhr.readyState===4){
                reject();
            }
        };
        xhr.send();
    });
}

function getActiveBookingId() {
    return new Promise((resolve, reject) => {
        var username = document.getElementById('username').value;
        var url = '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/BookingIdParse?username=' + encodeURIComponent(username)
            + '&status=' + encodeURIComponent("accepted");
        var xhr = new XMLHttpRequest();
        xhr.open("GET", url, true);
        xhr.onreadystatechange = function() {
            if (xhr.readyState === 4 && (xhr.status === 200 || xhr.status===201 || xhr.status===202)) {
                var booking = JSON.parse(xhr.responseText);
                document.getElementById('bookingId').value = booking.booking_id;
                resolve();
            }
            else if(xhr.readyState===4){
                reject();
            }
        };
        xhr.send();
    });
}

function getRequestedBookingId() {
    return new Promise((resolve, reject) => {
        var username = document.getElementById('username').value;
        var url = '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/BookingIdParse?username=' + encodeURIComponent(username)
            + '&status=' + encodeURIComponent("requested");

        var xhr = new XMLHttpRequest();
        xhr.open("GET", url, true);
        xhr.onreadystatechange = function() {
            if (xhr.readyState === 4 && (xhr.status === 200 || xhr.status===201 || xhr.status===202)) {
                var booking = JSON.parse(xhr.responseText);
                document.getElementById('requestedbookingId').value = booking.booking_id;
                resolve();
            }
            else if(xhr.readyState===4){
                reject();
            }
        };
        xhr.send();
    });
}

function showReviewForm() {
    return new Promise((resolve, reject) => {
        if (document.getElementById('keeperId').value !== '') {
            document.getElementById('reviewSection').style.display = "block";
        }
    });
}
function fetchAvailablePetKeepers(petType) {
    return new Promise((resolve, reject) => {
        var xhr = new XMLHttpRequest();
        xhr.open("GET", '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/FittingPetKeepers?petType=' + encodeURIComponent(petType),true);
        xhr.onreadystatechange = function () {
            if (xhr.readyState === 4 && xhr.status === 200) {
                var keepers = JSON.parse(xhr.responseText);
                Keepers = keepers; // Update the global Keepers array
                // console.log(keepers); // Add this line
                resolve(); // Resolve the promise after fetching
            } else if (xhr.readyState === 4) {
                console.error("Error fetching available pet keepers");
                reject(); // Reject the promise in case of error
            }
        };
        xhr.send();
    });
}

document.getElementById('showAvailablePetKeepers').addEventListener('click', function() {
    var button = this;
    var petType = document.getElementById('petType').textContent;

    if (!areKeepersShown) {
        fetchAvailablePetKeepers(petType).then(() => {
            sortKeepersByPrice();
            areKeepersShown = true;
            button.textContent = "Hide Available Pet Keepers";
        });
    } else {
        var listContainer = document.getElementById('availablePetKeepersList');
        listContainer.innerHTML = ''; // Hide the pet keepers
        areKeepersShown = false;
        button.textContent = "Show Available Pet Keepers";
    }
});

Keepers=[];
document.getElementById('sortByPriceButton').addEventListener('click', function() {
    sortKeepersByPrice();
});

function sortKeepersByPrice() {
    Keepers.sort(function(a, b) {
        let priceA = a.catkeeper === 'true' ? parseFloat(a.catprice) : parseFloat(a.dogprice);
        let priceB = b.catkeeper === 'true' ? parseFloat(b.catprice) : parseFloat(b.dogprice);
        return priceA - priceB;
    });
    displayKeepersWithPrice(Keepers);
}

function displayKeepersWithPrice(keepers) {
    var listContainer = document.getElementById('availablePetKeepersList');
    listContainer.innerHTML = '';
    keepers.forEach(function(keeper) {
        var keeperButton = document.createElement('button');
        keeperButton.textContent = `${keeper.firstname} ${keeper.lastname} - Price: ${keeper.catkeeper === 'true' ? keeper.catprice : keeper.dogprice}`;
        keeperButton.classList.add('keeper-button');
        keeperButton.onclick = function() {
            handleKeeperClick(keeper.username, keeper.catkeeper === 'true' ? keeper.catprice : keeper.dogprice);
        };
        listContainer.appendChild(keeperButton);
    });
}

document.getElementById('sortByDistanceButton').addEventListener('click', function() {
    sortKeepersByDistance();
});

function sortKeepersByDistance() {
    const xhr = new XMLHttpRequest();
    xhr.withCredentials = true;

    xhr.addEventListener('readystatechange', function () {
        if (this.readyState === this.DONE) {
            const response = JSON.parse(this.responseText);
            // Assuming each keeper is an origin and user's location is the single destination
            const distances = response.distances.map(row => row[0]);

            for (let i = 0; i < Keepers.length; i++) {
                Keepers[i].distance = distances[i];
            }

            Keepers.sort((a, b) => a.distance - b.distance);
            displayKeepersWithDistance(Keepers);
        }
    });

    const origins = Keepers.map(keeper => `${keeper.lat},${keeper.lon}`).join(';');
    const userLocation = `${lat},${lon}`; // User's lat, lon as a single destination

    xhr.open('GET', `https://trueway-matrix.p.rapidapi.com/CalculateDrivingMatrix?origins=${origins}&destinations=${userLocation}`);
    xhr.setRequestHeader('X-RapidAPI-Key', '403fdc4966msh0e2c9c67d4e7b5bp1add47jsn90474065b7c7');
    xhr.setRequestHeader('X-RapidAPI-Host', 'trueway-matrix.p.rapidapi.com');
    xhr.send();
}

function displayKeepersWithDistance(keepers) {
    var listContainer = document.getElementById('availablePetKeepersList');
    listContainer.innerHTML = '';
    keepers.forEach(function(keeper) {
        var keeperButton = document.createElement('button');
        keeperButton.textContent = `${keeper.firstname} ${keeper.lastname} - Distance: ${keeper.distance} meters`;
        keeperButton.classList.add('keeper-button');
        keeperButton.onclick = function() {
            handleKeeperClick(keeper.username, keeper.catkeeper === 'true' ? keeper.catprice : keeper.dogprice);
        };
        listContainer.appendChild(keeperButton);
    });
}

document.getElementById('sortByTimeButton').addEventListener('click', function() {
    sortKeepersByTime();
});

function sortKeepersByTime() {
    const xhr = new XMLHttpRequest();
    xhr.withCredentials = true;

    xhr.addEventListener('readystatechange', function () {
        if (this.readyState === this.DONE) {
            const response = JSON.parse(this.responseText);
            // Using the durations array for time
            const durations = response.durations.map(row => row[0]);

            for (let i = 0; i < Keepers.length; i++) {
                Keepers[i].time = durations[i];
            }

            Keepers.sort((a, b) => a.time - b.time);
            displayKeepersWithTime(Keepers);
        }
    });

    const origins = Keepers.map(keeper => `${keeper.lat},${keeper.lon}`).join(';');
    const userLocation = `${lat},${lon}`; // User's lat, lon as a single destination

    xhr.open('GET', `https://trueway-matrix.p.rapidapi.com/CalculateDrivingMatrix?origins=${origins}&destinations=${userLocation}`);
    xhr.setRequestHeader('X-RapidAPI-Key', '403fdc4966msh0e2c9c67d4e7b5bp1add47jsn90474065b7c7');
    xhr.setRequestHeader('X-RapidAPI-Host', 'trueway-matrix.p.rapidapi.com');
    xhr.send();
}

function displayKeepersWithTime(keepers) {
    var listContainer = document.getElementById('availablePetKeepersList');
    listContainer.innerHTML = '';
    keepers.forEach(function(keeper) {
        var keeperButton = document.createElement('button');
        keeperButton.textContent = `${keeper.firstname} ${keeper.lastname} - Time: ${keeper.time} seconds`;
        keeperButton.classList.add('keeper-button');
        keeperButton.onclick = function() {
            handleKeeperClick(keeper.username, keeper.catkeeper === 'true' ? keeper.catprice : keeper.dogprice);
        };
        listContainer.appendChild(keeperButton);
    });
}

function showKeepersWindow(){
    console.log("Entered keepersWindow")
    var requestId = document.getElementById('requestedbookingId').value;
    var acceptedId = document.getElementById('bookingId').value;
    if(requestId.trim()==='' && acceptedId.trim()===''){
        document.getElementById('keepersWindow').style.display='block';
    }
}

let selectedKeeperData = null; // Global or higher scoped variable to store selected keeper's data

function handleKeeperClick(keeperUsername, price) {
    // console.log("Clicked keeper username:", keeperUsername); // Check the username value
    selectedKeeperData = { keeperUsername, price };
    // console.log("Selected Keeper Data:", selectedKeeperData);

    const bookingSection = document.getElementById('bookingSection');
    bookingSection.innerHTML = '<h3>Enter a Final Date</h3>';

    const dateInput = document.createElement('input');
    dateInput.type = 'date';
    dateInput.id = 'finalDate';
    bookingSection.appendChild(dateInput);

    const bookingButton = document.createElement('button');
    bookingButton.textContent = 'Request Booking';
    bookingButton.onclick = requestBooking;
    bookingSection.appendChild(bookingButton);
}

function requestBooking() {
    const finalDate = document.getElementById('finalDate').value;
    if (!finalDate) {
        alert('Please select a date.');
        return;
    }

    const userUsername = document.getElementById('username').value;
    const currentDate = new Date().toISOString().split('T')[0];

    const xhr = new XMLHttpRequest();
    xhr.open("POST", '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/bookingInsert', true);
    xhr.setRequestHeader("Content-Type", "application/json");

    xhr.onreadystatechange = function () {
        if (xhr.readyState === 4 && xhr.status === 200) {
            alert("Booking request sent successfully");
            document.getElementById('keepersWindow').style.display='none';
            document.getElementById('availablePetKeepersList').style.display='none';
        } else if (xhr.readyState === 4) {
            alert("Error in booking request");
        }
    };

    var jsonData = JSON.stringify({
        "userUsername": userUsername,
        "keeperUsername": selectedKeeperData.keeperUsername,
        "keeperCharge": selectedKeeperData.price,
        "currentDate": currentDate,
        "finalDate": finalDate
    });

    console.log(jsonData);
    xhr.send(jsonData);
}

function changeBookingStatus(status) {
    var bookingId = document.getElementById('bookingId').value;

    var xhr = new XMLHttpRequest();
    xhr.open("POST", "/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/ChangeBookingStatus", true);
    xhr.setRequestHeader("Content-Type", "application/x-www-form-urlencoded");

    xhr.onreadystatechange = function() {
        if (xhr.readyState === 4 && xhr.status === 200) {
            console.log("Booking status updated to " + status);
            location.reload();
        } else if (xhr.readyState === 4) {
            console.error("Error updating booking status");
        }
    };

    xhr.send("bookingId=" + encodeURIComponent(bookingId) + "&status=" + encodeURIComponent(status));
}

function showFinishPrompt() {
    document.getElementById('finishBooking').style.display='block';
}