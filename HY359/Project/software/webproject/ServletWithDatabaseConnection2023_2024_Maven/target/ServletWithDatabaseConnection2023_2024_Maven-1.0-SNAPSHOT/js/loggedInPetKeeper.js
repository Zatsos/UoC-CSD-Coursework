document.getElementById('chatForm').addEventListener('submit', function(event) {
    event.preventDefault();
    askQuestion(document.getElementById('question').value);
});
function presetQuestion(question) {
    document.getElementById('question').value = question;
    askQuestion(question);
}
function askQuestion(question) {
    fetch('/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/ChatGPT', {
        method: 'POST',
        headers: {'Content-Type': 'application/json'},
        body: question
    })
        .then(response => response.text())
        .then(data => {
            document.getElementById('response').innerText = data;
        })
        .catch(error => {
            console.error('Error:', error);
        });
}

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

function getValues() {
    return new Promise((resolve, reject) => {
        var xhr = new XMLHttpRequest();
        xhr.open('GET', '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/returnLoggedValues', true);
        xhr.setRequestHeader('Content-Type', 'application/json');
        xhr.onreadystatechange = function() {
            if (xhr.readyState === 4) {
                if (xhr.status === 200) {
                    var response = JSON.parse(xhr.responseText);
                    // Process the first part of the response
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
                            } else if (key === "catkeeper") {
                                var catkeeper = document.getElementById("catkeeper");
                                catkeeper.checked = response[key];
                            } else if (key === "dogkeeper") {
                                var dogkeeper = document.getElementById("dogkeeper");
                                dogkeeper.checked = response[key];
                            } else {
                                var elem = document.getElementById(key);
                                if (elem) {
                                    elem.value = response[key];
                                }
                            }
                        }
                    }

                    fetch('/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/SecondaryInfoPK')
                        .then(response => response.json())
                        .then(data => {
                            if (data.error) {
                                console.error('Error fetching petkeeper info:', data.error);
                                reject(data.error);
                            } else {
                                displayPetKeeperInfo(data);
                                resolve();
                            }
                        })
                        .catch(error => {
                            console.error('Error:', error);
                            reject(error);
                        });
                } else {
                    reject("Error with status code: " + xhr.status);
                }
            }
        };
        xhr.send();
    });
}

document.getElementById("property").addEventListener("change", handleAccommodationChange);

document.getElementById("country").addEventListener("change", resetMap);
document.getElementById("city").addEventListener("change", resetMap);
document.getElementById("address").addEventListener("change", resetMap);

document.getElementById("showMap").addEventListener("click", createMap);
document.getElementById("verifyLocation").addEventListener("click", verifyLocation);

/**!!Functions!!**/
function populateReviews(reviews) {
    const reviewsList = document.getElementById('reviewsList'); // Ensure you have this element in HTML
    reviewsList.innerHTML = ''; // Clear existing reviews
    reviews.forEach(review => {
        const li = document.createElement('li');
        li.innerText = `${review.reviewText} - Score: ${review.reviewScore}`;
        reviewsList.appendChild(li);
    });
}
function displayPetKeeperInfo(data) {
    // Assuming you have corresponding HTML elements to show these values
    document.getElementById('totalBookings').innerText = data.totalBookings || '0';
    document.getElementById('totalHostingDays').innerText = data.totalHostingDays || '0';
    populateReviews(data.reviews || []);
}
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
        "property": document.getElementById('property').value,
        "propertydescription": document.getElementById('propertydescription').value,
        "catkeeper": document.getElementById('catkeeper').checked,
        "dogkeeper": document.getElementById('dogkeeper').checked,
        "dogprice": (document.getElementById('dogkeeper').checked ? document.getElementById('dogprice').value : 0),
        "catprice": (document.getElementById('catkeeper').checked ? document.getElementById('catprice').value : 0)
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

function getActiveBookingId() {
    return new Promise((resolve, reject) => {
        var username = document.getElementById('username').value;
        var url = '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/BookingIdParse?username=' + encodeURIComponent(username)
        + '&status=' + encodeURIComponent("accepted");

        var xhr = new XMLHttpRequest();
        xhr.open("GET", url, true);
        xhr.onreadystatechange = function() {
            if (xhr.readyState === 4) {
                if (xhr.status === 200 || xhr.status===201 || xhr.status===202) {
                    var booking = JSON.parse(xhr.responseText);
                    document.getElementById('bookingId').value = booking.booking_id;
                    resolve();
                } else {
                    reject("Error with status code: " + xhr.status);
                }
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

function fetchRequestedBookingDetails() {
    return new Promise((resolve, reject) => {
        var requestedBookingId = document.getElementById('requestedbookingId').value;
        var username = document.getElementById('username').value;

        if (!requestedBookingId) {
            console.error("No requested booking ID found");
            reject("No requested booking ID");
            return;
        }

        var url = '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/bookingInsert?requestedbookingId=' + encodeURIComponent(requestedBookingId);

        var xhr = new XMLHttpRequest();
        xhr.open("GET", url, true);
        xhr.onreadystatechange = function() {
            if (xhr.readyState === 4 && xhr.status === 200) {
                var bookingDetails = JSON.parse(xhr.responseText);
                console.log("Requested Booking Details:", bookingDetails);
                document.getElementById('bookingRequest').style.display='block';
                displayBookingRequest(bookingDetails);
                resolve(bookingDetails);
            } else if (xhr.readyState === 4) {
                console.error("Error fetching requested booking details");
                reject("Error in request");
            }
        };
        xhr.send();
    });
}

function displayBookingRequest(bookingDetails) {
    document.getElementById('petOwnerName').textContent = bookingDetails.petOwner.firstname + " " + bookingDetails.petOwner.lastname;
    document.getElementById('bookingDueDate').textContent = bookingDetails.booking.todate;
    document.getElementById('petType').textContent = bookingDetails.pet.type;
    document.getElementById('petBreed').textContent = bookingDetails.pet.breed;
    document.getElementById('petGender').textContent = bookingDetails.pet.gender;
    document.getElementById('petName').textContent = bookingDetails.pet.name;
    document.getElementById('petBirthYear').textContent = bookingDetails.pet.birthyear;
    document.getElementById('petWeight').textContent = bookingDetails.pet.weight;
    document.getElementById('petDescription').textContent = bookingDetails.pet.description;
    document.getElementById('petPhoto').src = bookingDetails.pet.photo;
}

function changeBookingStatus(status) {
    var bookingId = document.getElementById('requestedbookingId').value;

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